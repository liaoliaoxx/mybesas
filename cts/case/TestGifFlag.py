#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: wngyangrui
@copyright: Baidu Inc
@date: 2019.10.29
"""
from lib.feedasmodule.feedas_import import *
import time
import hashlib

class TestResponseModule(FeedAsCase):
    """
    post process module case
    """
    OWNER = "wangyangrui"
    RESTART = False
    quick = []
    slow = []
    daily = []
    ignorelist = ["ALL"] # TODO: need fix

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

    def testGifFlagTrue(self):
        """test gif flag true """

        confdict = {
                "DYNC_enable_gif_ziduan_parse": 1,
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
                "idea_id": 1, "bid": 300,
                "title":"basketball", "mt_id": 3,
                "mt_json": "{'title':'basketball','brand':'弘成学历机构-哈里魔法科学-3-3-4',"
                "'url':'http://m.zh','pictures':[{'image':'60.jpg'}],'reserved':{'siteid':666888, 'hasGif':true}}"}]
        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)

        self.t.feedas.restart()
        self.t.tester.sendReq('')
        exp_str = "get is_gif[1] from reserved"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "set_gif_flag_asplog succeed.is_gif is[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testGifFlagFalse(self):
        """test gif flag flase"""
        confdict = {
                "DYNC_enable_gif_ziduan_parse": 1,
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
                "idea_id": 1, "bid": 300,
                "title":"basketball", "mt_id": 3,
                "mt_json": "{'title':'basketball','brand':'弘成学历机构-哈里魔法科学-3-3-4',"
                "'url':'http://m.zh','pictures':[{'image':'60.jpg'}],'reserved':{'siteid':666888, 'hasGif':false}}"}]
        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)

        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "get is_gif[0] from reserved"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "set_gif_flag_asplog succeed.is_gif is[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testGifFlagNull(self):
        """test gif flag null"""
        confdict = {
                "DYNC_enable_gif_ziduan_parse": 1,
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
                "idea_id": 1, "bid": 300,
                "title":"basketball", "mt_id": 3,
                "mt_json": "{'title':'basketball','brand':'弘成学历机构-哈里魔法科学-3-3-4',"
                "'url':'http://m.zh','pictures':[{'image':'60.jpg'}],'reserved':{'siteid':666888}}"}]
        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)

        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "set_gif_flag_asplog succeed.is_gif is[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
