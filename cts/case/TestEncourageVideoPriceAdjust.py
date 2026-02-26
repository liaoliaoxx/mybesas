#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: hubinfeng
@copyright: Baidu Inc
@date: 2018.10.16
"""
from lib.feedasmodule.feedas_import import *
import time

class TestEncourageVideoPriceAdjust(FeedAsCase):
    """
    testEncourageVideoPriceAdjust
    """

    OWNER = "hubinfeng"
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
                '{"key":"tu", "value":"test_tu"}, {"key": "fenrun_1408", "value_list":[' \
                    '{"key":"wi","value":"1408_wi"},' \
                    '{"key":"fn","value":"1408_fn"},' \
                    '{"key":"ctk","value":"1408_ctk"},' \
                    '{"key":"tu","value":"1408_tu"},' \
                    '{"key":"adclass", "value":"1408_adclass"},' \
                    '{"key":"tm","value":"1408_tm"},' \
                    '{"key":"acid","value":"1408_acid"},' \
                    '{"key":"sdk_v","value":"1408_sdkv"},' \
                    '{"key":"ssp","value":"1408_ssp"},' \
                    '{"key":"td","value":"1408_td"},' \
                    '{"key":"ch","value":"1408_ch"},' \
                    '{"key":"nttp","value":"1408_nttp"},' \
                    '{"key":"app_sid","value":"1408_appsid"}]}]}'
        confdict = {
            "src_num":1,
            "src_id_0":1408,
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

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 72)
        self.t.feedas.ModifyConfByCfmod("src_info",
                "src_infos[src_id=1408].product_type",
                "5")
        self.t.feedas.ModifyConfByCfmod("src_info",
                "src_infos[src_id=1408].gid",
                "72")

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=72].stra_desc[name=smart_bid]." \
                "plugin_desc[plugin_name=bes_smart_bid].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=72].stra_desc[name=price]." \
                "plugin_desc[plugin_name=calc_vcg_price].alive", 1)
        self.t.feedas.InsertConfByCfmod("strategy_plugin",
                "gid_conf[gid=72].stra_desc[name=price]." \
                "plugin_desc[plugin_name=calc_vcg_price].plugin_params.encourage_vido_price_adjust_srcids", 1408)
        self.t.feedas.InsertConfByCfmod("strategy_plugin",
                "gid_conf[gid=72].stra_desc[name=price]." \
                "plugin_desc[plugin_name=calc_vcg_price].plugin_params.is_active_price_adjust", 1)



        confdict = {
            "DYNC_notice_add_tu_appsid_fix": "1",
            }
        self.t.feedas.setConfsValue("switches", **confdict)

    def testEncourageVideoPriceAdjust_1(self):
        """testEncourageVideoPriceAdjust_1"""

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

        exp_str = "encourage_video_price_adjust hit default user dict: app_sid[1408_appsid], user_id[2], ratio[0.800000], is_open[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "encourage_video_price_adjust, adv[2222] after_adjust[2400]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "encourage_video_price_adjust hit default user dict: app_sid[1408_appsid], user_id[4], ratio[0.800000], is_open[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "encourage_video_price_adjust hit dict: app_sid[1408_appsid], user_id[1], ratio[0.800000], is_open[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "encourage_video_price_adjust, adv[1] after_adjust[2400]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
