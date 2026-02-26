#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: zhouzhiyong03
@copyright: Baidu Inc
@date: 2021.06.09
"""
from lib.feedasmodule.feedas_import import *
import time
import hashlib

class TestResponseModule(FeedAsCase):
    """
    post process module case
    """
    OWNER = "zhouzhiyong03"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = ["testC2sTrue"] # TODO: need fix

    def setUp(self):
        """公用配置等可在这里写"""
        # 本文件公用配置
        confdict = {
                    "DYNC_use_adrest":"1",
                    "DYNC_adrest_log":"1",
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;wbwsver:"\
                "IE_explorer;wosver:windows;wbwsid:800;wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2",
            "request_time":12345678
        }

        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.ModifyConfByCfmod("style_plugin", "style_stage_desc[stage_name=adv_mt_json_process]"
                ".style_strategy_desc[strategy_name=general_mt_process].style_plugin_desc[plugin_name=set_c2s_status]"
                ".alive", "1")

    def testC2sTrue(self):
        """test c2s flag true """

        confdict = {
                "DYNC_enable_dmp_raw_data_list_parse": 1,
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("global_params", "pc_bes_dmp_srcids", "1288")
        self.t.feedas.ModifyConfByCfmod("style_plugin", "style_stage_desc[stage_name=pv_prepare]."
        "style_strategy_desc[strategy_name=truncate]."
        "style_plugin_desc[plugin_name=multiadvlist_pv_truncate].alive", 0)

        # set feedproxy stub
        feedproxydata = FeedAsFeedProxyStubData()
        update = [{"user_id": 12306, "plan_id": 1, "unit_id": 1, "winfo_id": 1,
                "idea_id": 1, "bid": 300, "ad_type": 5001,
                "title":"basketball", "mt_id": 3,
                "mt_json": "{'title':'basketball','brand':'弘成学历机构-哈里魔法科学-3-3-4',"
                "'url':'http://m.zh','pictures':[{'image':'60.jpg'}],'reserved':{'siteid':666888, 'isC2s':1}}"}]
        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)

        self.t.feedas.restart()
        self.t.tester.sendReq('')
        exp_str = "enable adtype[5001] for c2s"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get is_c2s[1] from pa estore c2s userid whitelist dict"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "need to set c2s status[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "is c2s, do not set feedback_url to ext"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testC2sFalse(self):
        """test c2s flag flase"""
        confdict = {
                "DYNC_enable_dmp_raw_data_list_parse": 1,
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("global_params", "pc_bes_dmp_srcids", "1288")
        self.t.feedas.ModifyConfByCfmod("style_plugin", "style_stage_desc[stage_name=pv_prepare]."
                "style_strategy_desc[strategy_name=truncate]."
                "style_plugin_desc[plugin_name=multiadvlist_pv_truncate].alive", 0)
        # set feedproxy stub
        feedproxydata = FeedAsFeedProxyStubData()
        update = [{"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 1,
                "idea_id": 1, "bid": 300, "ad_type": 5001,
                "title":"basketball", "mt_id": 3,
                "mt_json": "{'title':'basketball','brand':'弘成学历机构-哈里魔法科学-3-3-4',"
                "'url':'http://m.zh','pictures':[{'image':'60.jpg'}],'reserved':{'siteid':666888, 'isC2s':0}}"}]
        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)

        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "get is_c2s[1] from pa estore c2s userid whitelist dict"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "is c2s, do not set feedback_url to ext"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))

    def testC2sNull(self):
        """test c2s flag null"""
        confdict = {
                "DYNC_enable_dmp_raw_data_list_parse": 1,
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("global_params", "pc_bes_dmp_srcids", "1288")

        self.t.feedas.ModifyConfByCfmod("style_plugin", "style_stage_desc[stage_name=pv_prepare]."
                "style_strategy_desc[strategy_name=truncate]."
                "style_plugin_desc[plugin_name=multiadvlist_pv_truncate].alive", 0)

        # set feedproxy stub
        feedproxydata = FeedAsFeedProxyStubData()
        update = [{"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 1,
                "idea_id": 1, "bid": 300, "ad_type": 5001,
                "title":"basketball", "mt_id": 3,
                "mt_json": "{'title':'basketball','brand':'弘成学历机构-哈里魔法科学-3-3-4',"
                "'url':'http://m.zh','pictures':[{'image':'60.jpg'}],'reserved':{'siteid':666888}}"}]
        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)

        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "get is_c2s[1] from pa estore c2s userid whitelist dict"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "is c2s, do not set feedback_url to ext"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
