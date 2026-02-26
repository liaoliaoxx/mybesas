#!/usr/bin/env python
# -*- coding:utf-8 -*-
"""
@author: zhangying45
@copyright: Baidu Inc
@date: 2018.07.17
"""

from lib.feedasmodule.feedas_import import *
from lib.feedasmodule.feedas_xboxstub import FeedAsXboxStubData
from lib.commonlib.asserts import AssertTrue
from lib.feedasmodule.feedas_module import FeedAsModule
from lib.feedasmodule.feedas_case import FeedAsCase
from lib.feedasmodule.feedas_feedproxystub import FeedAsFeedProxyStubData


class TestSdkApplist(FeedAsCase):
    """
    TestSdkApplist
    """
    OWNER = "zhangying45"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        confdict = {
            "src_num": 1,
            "src_id_0": 1288,
            "req_num_0": 3,
            "passport": 32432432,
            "mob_cuid": "9EE5CDEAA29D10B31F940C434A447B9D",
            "req_print": "wadptid:1;wuid:wiaui_1309841333_7833;wosid:1;\
            wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;cuid:9EE5CDEAA29D10B31F940C434A447B9D"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.setGflag("enable_feed_user_xbox_center", "yes")

    def testCuidInXbox(self):
        """
        test xbox include cuid
        """
        confdict = {
                "DYNC_sdk_applist_xbox": "1",
                "DYNC_add_user_xbox_center": "1"
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("src_info", \
                "src_infos[src_id=1288].product_type", \
                "5")
        self.t.feedas.ModifyConfByCfmod("src_info", \
                "src_infos[src_id=1288].is_use_applist_from_sdklog", \
                "1")

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"idea_id": 0, "winfo_id": 0, "user_id": 0, "plan_id": 0},
                  {"idea_id": 1, "winfo_id": 1, "user_id": 1, "plan_id": 1},
                  {"idea_id": 2, "winfo_id": 2, "user_id": 2, "plan_id": 2}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        xboxData1 = {"status":"0", "result_status":"0", "result":{"applist":[111,222]}}
        mapperdata = FeedAsXboxStubData()
        xboxInfo = [xboxData1]
        mapperdata.setBesSdkApplist_MapperData(len(xboxInfo), xboxInfo)
        self.t.xboxstub.setMapper(mapperdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "register_request table_name:BesSdkApplist"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "sdk applist add cuid 9EE5CDEAA29D10B31F940C434A447B9D"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "sdk appid [111]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "set sdk applist 111 succ"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testCuidNotInXbox(self):
        """
        test xbox not include cuid
        """
        confdict = {
                "DYNC_sdk_applist_xbox": "1",
                "DYNC_add_user_xbox_center": "1"
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("src_info", \
                "src_infos[src_id=1288].product_type", \
                "5")

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"idea_id": 0, "winfo_id": 0, "user_id": 0, "plan_id": 0},
                  {"idea_id": 1, "winfo_id": 1, "user_id": 1, "plan_id": 1},
                  {"idea_id": 2, "winfo_id": 2, "user_id": 2, "plan_id": 2}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        xboxData1 = {"status":"1", "result_status":"1", "result":{"applist":[111,222]}}
        mapperdata = FeedAsXboxStubData()
        xboxInfo = [xboxData1]
        mapperdata.setBesSdkApplist_MapperData(len(xboxInfo), xboxInfo)
        self.t.xboxstub.setMapper(mapperdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "register_request table_name:BesSdkApplist"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "sdk applist add cuid 9EE5CDEAA29D10B31F940C434A447B9D"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "sdk appid [111]"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "set sdk applist 111 succ"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
    
    def testAddIad(self):
        """
        test sdk applist add to iad realtime
        """
        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"os_id","value":"2"}, ' \
                                                 '{"key":"refresh_state","value":"2"}, ' \
                                                 '{"key":"refresh_count","value":"5"},' \
                                                 '{"key":"min_cpm", "value":"5100"},' \
                                                 '{"key":"fenrun_1288","value_list":[' \
                                                     '{"key":"tu","value":"5555555"},' \
                                                     '{"key":"app_sid","value":"c1a9b633"}]},'\
                                                 '{"key":"fc_mt_whitelist_new","value_list":[' \
                                                 '{"key":"mt_id_1", "value":"3177"},' \
                                                 '{"key":"mt_id_2", "value":"3177,16524"}]}]}'

        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":3,
            "passport":987654321,
            "refer":"https://xianzhao.refer",
                "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                    "wnettype:2;ua:liuxianzhao_ua_11;" \
                    "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                    "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        confdict = {
                "DYNC_sdk_applist_xbox": "1", 
                "DYNC_add_user_xbox_center": "1",
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("src_info", \
                "src_infos[src_id=1288].product_type", \
                "5")
        self.t.feedas.ModifyConfByCfmod("src_info", \
                "src_infos[src_id=1288].is_use_applist_from_sdklog", \
                "1")
        xboxData1 = {"status": "0", "result_status": "0", "result": {"applist": [111, 222]}}
        mapperdata = FeedAsXboxStubData()
        xboxInfo = [xboxData1]
        mapperdata.setBesSdkApplist_MapperData(len(xboxInfo), xboxInfo)
        self.t.xboxstub.setMapper(mapperdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()


        exp_str = "sdk appid [111]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "set sdk applist 111 succ"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "sdkapplist_add_iad is on and iad_id=0"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "add iad before: iad_id[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "chage iad_id: bid[1] appid[111]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "chage iad_id: bid[2] appid[222]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "add iad after: iad_id[7]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "mtj applist flag is [1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "mtj applist num is [2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testSdkIad(self):
        """
        test sdk reatime applist 
        """
        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"os_id","value":"2"}, ' \
                                                 '{"key":"refresh_state","value":"2"}, ' \
                                                 '{"key":"refresh_count","value":"5"},' \
                                                 '{"key":"min_cpm", "value":"5100"},' \
                                                 '{"key":"iad", "value":"11"},' \
                                                 '{"key":"fenrun_1288","value_list":[' \
                                                     '{"key":"tu","value":"5555555"},' \
                                                     '{"key":"app_sid","value":"c1a9b633"}]},'\
                                                 '{"key":"fc_mt_whitelist_new","value_list":[' \
                                                 '{"key":"mt_id_1", "value":"3177"},' \
                                                 '{"key":"mt_id_2", "value":"3177,16524"}]}]}'
        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":3,
            "passport":987654321,
            "refer":"https://xianzhao.refer",
                "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                    "wnettype:2;ua:liuxianzhao_ua_11;" \
                    "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                    "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        confdict = {
                "DYNC_sdk_applist_xbox": "1", 
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("src_info", \
                "src_infos[src_id=1288].product_type", \
                "5")
        self.t.feedas.ModifyConfByCfmod("src_info", \
                "src_infos[src_id=1288].is_use_applist_from_sdklog", \
                "1")
        xboxData1 = {"status": "0", "result_status": "0", "result": {"applist": [111, 222]}}
        mapperdata = FeedAsXboxStubData()
        xboxInfo = [xboxData1]
        mapperdata.setBesSdkApplist_MapperData(len(xboxInfo), xboxInfo)
        self.t.xboxstub.setMapper(mapperdata)
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "sdk applist flag is [1], num is [2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testMtjCuidInXbox(self):
        """
        test mtj xbox include cuid
        """
        confdict = {
                "DYNC_sdk_applist_xbox": "1",
                "DYNC_enable_add_mtj_xbox_suffix": "1",
                "DYNC_add_user_xbox_center": "1"
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("src_info", \
                "src_infos[src_id=1288].product_type", \
                "5")
        self.t.feedas.ModifyConfByCfmod("src_info", \
                "src_infos[src_id=1288].is_use_applist_from_sdklog", \
                "1")

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"idea_id": 0, "winfo_id": 0, "user_id": 0, "plan_id": 0},
                  {"idea_id": 1, "winfo_id": 1, "user_id": 1, "plan_id": 1},
                  {"idea_id": 2, "winfo_id": 2, "user_id": 2, "plan_id": 2}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        xboxData1 = {"status": "0", "result_status": "0", "result": {"applist": [111, 222]}}
        mapperdata = FeedAsXboxStubData()
        xboxInfo = [xboxData1]
        mapperdata.setBesSdkApplist_MapperData(len(xboxInfo), xboxInfo)
        self.t.xboxstub.setMapper(mapperdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "register_request table_name:BesSdkApplist"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "mtj applist add cuid 9EE5CDEAA29D10B31F940C434A447B9D__"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "sdk appid [111]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "set sdk applist 111 succ"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
