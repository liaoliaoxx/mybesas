#!/usr/bin/env python
# -*- coding: utf-8 -*-
########################################################################
# 
# Copyright (c) 2019 Baidu.com, Inc. All Rights Reserved
# 
########################################################################
 
"""
File: cts/case/TestSrcPlanAdjustBid.py
Author: xiejun02(xiejun02@baidu.com)
Date: 2019/06/12 21:20:45
"""
from lib.feedasmodule.feedas_import import FeedAsCase
from lib.feedasmodule.feedas_import import FeedAsFeedProxyStubData
from lib.feedasmodule.feedas_import import AssertTrue
from lib.feedasmodule.feedas_import import SrcMingtouPlanDict

class TestSrcPlanAdjustBid(FeedAsCase):
    """
     test src plan adjust bid
    """

    OWNER = "xiejun02"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """公用配置等可在这里写"""
        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"refresh_count","value":"5"},' \
                '{"key":"app_sid", "value":"test_appsid"},' \
                '{"key":"tu", "value":"test_tu"}, {"key": "fenrun_1511", "value_list":[' \
                    '{"key":"wi","value":"1511_wi"},' \
                    '{"key":"fn","value":"1511_fn"},' \
                    '{"key":"ctk","value":"1511_ctk"},' \
                    '{"key":"tu","value":"1511_tu"},' \
                    '{"key":"adclass", "value":"1511_adclass"},' \
                    '{"key":"tm","value":"1511_tm"},' \
                    '{"key":"acid","value":"1511_acid"},' \
                    '{"key":"sdk_v","value":"1511_sdkv"},' \
                    '{"key":"ssp","value":"1511_ssp"},' \
                    '{"key":"td","value":"1511_td"},' \
                    '{"key":"ch","value":"1511_ch"},' \
                    '{"key":"nttp","value":"1511_nttp"},' \
                    '{"key":"app_sid","value":"1511_appsid"}]}]}'
        confdict = {
            "src_num":1,
            "src_id_0":1511,
            "req_num_0":1,
            "passport":987654321,
            "refer":"https://xianzhao.refer",
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                    "wnettype:2;ua:hewu_ua_11;" \
                    "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                    "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        src_plan_dict = SrcMingtouPlanDict()
        src_plan_dict.append(**{"src_id": 1511, "plan_id":1})
        self.t.feedas.setReloadFile(SrcMingtouPlanDict, src_plan_dict)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 99)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=99].stra_desc[name=smart_bid]." \
                "plugin_desc[plugin_name=src_antou_plan_adjust_bid].alive", 1) 
        
    def testSrcPlanAdjustBid(self):
        """test src plan adjust bid"""
        proxydata = FeedAsFeedProxyStubData()
        update = [{"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 1,
                "idea_id": 1, "bid": 9999,
                "title":"basketball", "mt_id": 3,
                "mt_json": "{'title':'basketball','brand':'shaguapai',"
                "'url':'http://m.zh','pictures':[{'image':'60.jpg'}]}"},
                {"user_id": 2, "plan_id": 2, "unit_id": 2, "winfo_id": 2,
                "idea_id": 2, "bid": 9999, "bid_type":1,
                "title":"basketball", "mt_id": 3,
                "mt_json": "{'title':'basketball','brand':'shaguapai',"
                "'url':'http://m.zh','pictures':[{'image':'60.jpg'}]}"},
                ]

        proxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(proxydata)
        self.t.feedas.restart()
        self.t.tester.sendReq()
        
        expstr = "[need_adjust_bid] adv[1] found in dict"
        AssertTrue(self.t.checker.checkWfLogfromStr(expstr))
        expstr = "[src_antou_plan_adjust_bid] adv[1],vertical_video_adjust_bid[9999]"
        AssertTrue(self.t.checker.checkWfLogfromStr(expstr))
        expstr = "[src_antou_plan_adjust_bid] adv[2],vertical_video_adjust_bid[4999]"
        AssertTrue(self.t.checker.checkWfLogfromStr(expstr))
