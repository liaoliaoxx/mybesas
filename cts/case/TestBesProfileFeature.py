#!/usr/bin/env python
# -*- coding:utf-8 -*-
"""
@author: niupeng
@copyright: Baidu Inc
@date: 2020.02.15
"""

from lib.feedasmodule.feedas_import import *
from lib.feedasmodule.feedas_xboxstub import FeedAsXboxStubData
from lib.commonlib.asserts import AssertTrue
from lib.feedasmodule.feedas_module import FeedAsModule
from lib.feedasmodule.feedas_case import FeedAsCase
from lib.feedasmodule.feedas_feedproxystub import FeedAsFeedProxyStubData


class TestBesQueryProfile(FeedAsCase):
    """
    TestBesQueryProfile3day
    """
    OWNER = "niupeng"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """
        initial data
        """
        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"os_id","value":"2"}, ' \
                                                 '{"key":"refresh_state","value":"2"}, ' \
                                                 '{"key":"refresh_count","value":"5"},' \
                                                 '{"key":"min_cpm", "value":"5100"},' \
                                                 '{"key":"fenrun_1288","value_list":[' \
                                                '{"key":"tu","value":"5555555"},' \
                                                '{"key":"app_sid","value":"c1a9b633"}]},'\
                                                '{"key":"device_id","value":"asdfasdfasdfasdfa123"},'\
                                                 '{"key":"fc_mt_whitelist_new","value_list":[' \
                                                 '{"key":"mt_id_1", "value":"3177"},' \
                                                 '{"key":"mt_id_2", "value":"3177,16524"}]}]}'
        confdict = {
            "src_num": 1,
            "src_id_0": 1288,
            "req_num_0": 3,
            "passport": 32432432,
            "flow_type":1,
            "mob_cuid": "9EE5CDEAA29D10B31F940C434A447B9D",
            "baidu_id": "9EE5CDEAA29D10B31F940C434A447B9C",
            "general_trans_data":general_trans_data,
            "req_print": "wadptid:1;wuid:wiaui_1309841333_7833;wosid:1;\
             wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;cuid:9EE5CDEAA29D10B31F940C434A447B9D"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

    def testDontUseCuidAndBaiduid(self):
        """
        test dont use cuid and baiduid for bes profile xbox
        """
        self.t.feedas.setGflag("use_feedbes_xbox")
        confdict = {
                "DYNC_bes_profile_xbox_list": "1",
                "DYNC_add_user_xbox_center": "1",
                "DYNC_bes_profile_dont_use_cuid_baiduid": "1"
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("src_info", \
                "src_infos[src_id=1288].product_type", \
                "5")
        self.t.feedas.ModifyConfByCfmod("global_params",
                "bes_profile_xbox_key", 1)

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"idea_id": 0, "winfo_id": 0, "user_id": 0, "plan_id": 0},
                  {"idea_id": 1, "winfo_id": 1, "user_id": 1, "plan_id": 1},
                  {"idea_id": 2, "winfo_id": 2, "user_id": 2, "plan_id": 2}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        xboxData1 = {"status": "0", "result_status": "0", "result":
            {"profile":["total^C16-0^Aideaid^C1234:10-0^B4567:6-0"]}}
        mapperdata = FeedAsXboxStubData()
        xboxInfo = [xboxData1]
        mapperdata.setFeedbesXbox_MapperData(len(xboxInfo), xboxInfo)
        self.t.xboxstub.setMapper(mapperdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "BesProfileXboxRequest dont use cuid and baiduid"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testUseDeviceId(self):
        """
        test use deviceid for bes profile xbox
        """
        self.t.feedas.setGflag("use_feedbes_xbox")
        confdict = {
                "DYNC_bes_profile_xbox_list": "1",
                "DYNC_add_user_xbox_center": "1",
                "DYNC_bes_profile_use_device_id": "1"
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("src_info", \
                "src_infos[src_id=1288].product_type", \
                "5")
        self.t.feedas.ModifyConfByCfmod("global_params",
                "bes_profile_xbox_key", 1)
        self.t.feedas.ModifyConfByCfmod("src_info", \
                "src_infos[src_id=1288].flow_type", "2")

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"idea_id": 0, "winfo_id": 0, "user_id": 0, "plan_id": 0},
                  {"idea_id": 1, "winfo_id": 1, "user_id": 1, "plan_id": 1},
                  {"idea_id": 2, "winfo_id": 2, "user_id": 2, "plan_id": 2}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        xboxData1 = {"status": "0", "result_status": "0", "result":
            {"profile":["total^C16-0^Aideaid^C1234:10-0^B4567:6-0"]}}
        mapperdata = FeedAsXboxStubData()
        xboxInfo = [xboxData1]
        mapperdata.setFeedbesXbox_MapperData(len(xboxInfo), xboxInfo)
        self.t.xboxstub.setMapper(mapperdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "besProfile key is : 9EE5CDEAA29D10B31F940C434A447B9C"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "besProfile key is : 9EE5CDEAA29D10B31F940C434A447B9D"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "besProfile key is : asdfasdfasdfasdfa123"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
       
    def testBesProfileAsplogShitu(self):
        """
        test set asplog for bes profile shitu
        """
        self.t.feedas.setGflag("use_feedbes_xbox")
        confdict = {
                "DYNC_bes_profile_xbox_list": "1",
                "DYNC_add_user_xbox_center": "1",
                "DYNC_bes_profile_use_device_id": "1",
                "DYNC_bes_profile_feature": "1",                
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("src_info", \
                "src_infos[src_id=1288].product_type", \
                "5")
        self.t.feedas.ModifyConfByCfmod("global_params",
                "bes_profile_xbox_key", 1)
        self.t.feedas.ModifyConfByCfmod("global_params",
                "bes_profile_srcids", "1288")
        self.t.feedas.ModifyConfByCfmod("src_info", \
                "src_infos[src_id=1288].flow_type", "2")

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"idea_id": 0, "winfo_id": 0, "user_id": 0, "plan_id": 0},
                  {"idea_id": 1, "winfo_id": 1, "user_id": 1, "plan_id": 1},
                  {"idea_id": 2, "winfo_id": 2, "user_id": 2, "plan_id": 2}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        xboxData1 = {"status": "0", "result_status": "0", "result": {"profile":
            ["total^C1-0^Acmatch^C700:1-0^Aideaid^C171731010016:1-0^A\
title^C定西，耳鸣耳聋，听不清？影响生活:1-0^Abidword^C智能定向:1-0^Am\
t^C3177:1-0^Atu^C5943405:1-0^Acn^Ca2c12be8_cpr:1-0^Amedia_id^C100677:\
1-0^Amedia_category^C0:1-0"]}}
        xboxData2 = {"status": "0", "result_status": "0", "result": {"profile":
            ["total^C2-0^Acmatch^C700:1-0^Aideaid^C171731010016:1-0^A\
title^C定西，耳鸣耳聋，听不清？影响生活:1-0^Abidword^C智能定向:1-0^Am\
t^C3177:1-0^Atu^C5943405:1-0^Acn^Ca2c12be8_cpr:1-0^Amedia_id^C100677:\
1-0^Amedia_category^C0:1-0"]}}
        xboxData3 = {"status": "0", "result_status": "0", "result": {"profile":
            ["total^C3-0^Acmatch^C700:1-0^Aideaid^C171731010016:1-0^B1233222:9-2^A\
title^C定西，耳鸣耳聋，听不清？影响生活:1-0^Abidword^C智能定向:1-0^Am\
t^C3177:1-0^Atu^C5943405:1-0^Acn^Ca2c12be8_cpr:1-0^Amedia_id^C100677:\
1-0^Amedia_category^C0:1-0"]}}
        mapperdata = FeedAsXboxStubData()
        xboxInfo = [xboxData1, xboxData2, xboxData3]
        mapperdata.setFeedbesXbox_MapperData(len(xboxInfo), xboxInfo)
        self.t.xboxstub.setMapper(mapperdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "total[3-0] cmatch[700:1-0] mtid[3177:1-0] tu[5943405:1-0] \
media_id[100677:1-0] media_category[0:1-0] cn[a2c12be8_cpr:1-0]" 
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str)) 

    def testBesIdeaidAndTitleProfileAsplog(self):
        """
        test set asplog for bes ideaid/title profile
        """
        self.t.feedas.setGflag("use_feedbes_xbox")
        confdict = {
                "DYNC_bes_profile_xbox_list": "1",
                "DYNC_add_user_xbox_center": "1",
                "DYNC_bes_profile_use_device_id": "1",
                "DYNC_bes_profile_feature": "1",
                "DYNC_enable_bes_ideaid_and_title_profile_shitu": "1"
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("src_info", \
                "src_infos[src_id=1288].product_type", \
                "5")
        self.t.feedas.ModifyConfByCfmod("global_params",
                "bes_profile_xbox_key", 1)
        self.t.feedas.ModifyConfByCfmod("global_params",
                "bes_profile_srcids", "1288")
        self.t.feedas.ModifyConfByCfmod("src_info", \
                "src_infos[src_id=1288].flow_type", "2")

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"idea_id": 0, "winfo_id": 0, "user_id": 0, "plan_id": 0},
                  {"idea_id": 1, "winfo_id": 1, "user_id": 1, "plan_id": 1},
                  {"idea_id": 2, "winfo_id": 2, "user_id": 2, "plan_id": 2}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        xboxData1 = {"status": "0", "result_status": "0", "result": {"profile":
            ["total^C1-0^Acmatch^C700:1-0^Aideaid^C171731010016:1-0^A\
title^C定西，耳鸣耳聋，听不清？影响生活:1-0^Abidword^C智能定向:1-0^Am\
t^C3177:1-0^Atu^C5943405:1-0^Acn^Ca2c12be8_cpr:1-0^Amedia_id^C100677:\
1-0^Amedia_category^C0:1-0"]}}
        xboxData2 = {"status": "0", "result_status": "0", "result": {"profile":
            ["total^C2-0^Acmatch^C700:1-0^Aideaid^C171731010016:1-0^A\
title^C定西，耳鸣耳聋，听不清？影响生活:1-0^Abidword^C智能定向:1-0^Am\
t^C3177:1-0^Atu^C5943405:1-0^Acn^Ca2c12be8_cpr:1-0^Amedia_id^C100677:\
1-0^Amedia_category^C0:1-0"]}}
        xboxData3 = {"status": "0", "result_status": "0", "result": {"profile":
            ["total^C3-0^Acmatch^C700:1-0^Aideaid^C171731010016:1-0^B1233222:9-2^A\
title^C定西，耳鸣耳聋，听不清？影响生活:1-0^Abidword^C智能定向:1-0^Am\
t^C3177:1-0^Atu^C5943405:1-0^Acn^Ca2c12be8_cpr:1-0^Amedia_id^C100677:\
1-0^Amedia_category^C0:1-0"]}}
        mapperdata = FeedAsXboxStubData()
        xboxInfo = [xboxData1, xboxData2, xboxData3]
        mapperdata.setFeedbesXbox_MapperData(len(xboxInfo), xboxInfo)
        self.t.xboxstub.setMapper(mapperdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "total[3-0] cmatch[700:1-0] mtid[3177:1-0] tu[5943405:1-0] \
media_id[100677:1-0] media_category[0:1-0] cn[a2c12be8_cpr:1-0] \
ideaid[171731010016:1-0^B1233222:9-2] title[定西，耳鸣耳聋，听不清？影响生活:1-0]" 
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str)) 
