#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: hubinfeng
@copyright: Baidu Inc
@date: 2018.12.09
"""
from lib.feedasmodule.feedas_import import *
import time

class TestEncourageVideoCPAFilter(FeedAsCase):
    """
    TestEncourageVideoCPAFilter
    """

    OWNER = "hubinfeng"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """公用配置等可在这里写"""

        confdict = {
            "src_num":1, 
            "user_id":1, 
            "src_id_0":1408,
            "req_num_0":3,
            "passport":987654321,
            "target_url":"www.baidu.com",
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"screen_direction\",\"value\":\"0\"},"
                "{\"key\":\"idfa_md5\",\"value\":\"123456789ABCD\"},"
                "{\"key\":\"thread_title\",\"value\":\"test4\"}"
            "]}",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;"\
                    "wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }    
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 72)
        self.t.feedas.ModifyConfByCfmod("src_info",
                "src_infos[src_id=1408].product_type",
                "5")
        self.t.feedas.ModifyConfByCfmod("src_info",
                "src_infos[src_id=1408].gid",
                "72")

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=72].stra_desc[name=filter]." \
                "plugin_desc[plugin_name=control_cpa_filter].alive", 1)

        confdict = {
            "DYNC_add_appsid_into_bes_fenrun": "1",
            "DYNC_encourage_video": "1",
            "DYNC_notice_add_tu_appsid_fix": "1",
            }
        self.t.feedas.setConfsValue("switches", **confdict)

    def testControlCPAFilter_will_be_delete(self):
        """testEncourageCPA"""
        # set idea_ctrq dict stub
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":1, "ctrq":35000})
        idea_ctrq_dict.append(**{"idea_id":2, "ctrq":30000})
        idea_ctrq_dict.append(**{"idea_id":3, "ctrq":25000})
        idea_ctrq_dict.append(**{"idea_id":4, "ctrq":20000})
        self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)

         # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 1,
                "idea_id": 1, "bid": 3000, "bid_type": 1},
                {"idea_id":2222, "unit_id":456, "user_id":2, "bid":3000, "ad_type":4, "bid_type":3,
                    "ocpc_bid":500, "ocpc_level":2, "trans_type":1, "trans_form":1},
                {"user_id": 3, "plan_id": 3, "unit_id": 3, "winfo_id": 3,
                "idea_id": 3, "bid": 300, "bid_type": 1},
                {"user_id": 4, "plan_id": 4, "unit_id": 4, "winfo_id": 4,
                "idea_id": 4, "bid": 300, "bid_type": 1},]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "before cpa filter, adv num:4"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "hit dict for control_cpa_filter device_id[123456789ABCD] plan_id[1] cmatch[794]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "hit dict for common control_cpa_filter device_id[123456789ABCD] plan_id[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "filter adv [1] for control_cpa_filter"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "filter adv [2222] for control_cpa_filter"
