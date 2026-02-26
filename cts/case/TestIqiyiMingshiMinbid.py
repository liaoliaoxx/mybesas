#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: zhangying
@copyright: Baidu Inc
@date: 2018.10.08
"""
from lib.feedasmodule.feedas_import import *
import time

class TestIqiyiMingshiMinbid(FeedAsCase):
    """
    bes mingshi minbid
    """

    OWNER = "zhangying"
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
                '{"key":"tu", "value":"test_tu"}, {"key": "fenrun_1378", "value_list":[' \
                    '{"key":"wi","value":"1378_wi"},' \
                    '{"key":"fn","value":"1378_fn"},' \
                    '{"key":"ctk","value":"1378_ctk"},' \
                    '{"key":"tu","value":"1378_tu"},' \
                    '{"key":"adclass", "value":"1378_adclass"},' \
                    '{"key":"tm","value":"1378_tm"},' \
                    '{"key":"acid","value":"1378_acid"},' \
                    '{"key":"sdk_v","value":"1378_sdkv"},' \
                    '{"key":"ssp","value":"1378_ssp"},' \
                    '{"key":"td","value":"1378_td"},' \
                    '{"key":"ch","value":"1378_ch"},' \
                    '{"key":"nttp","value":"1378_nttp"},' \
                    '{"key":"app_sid","value":"1378_appsid"}]}]}'
        confdict = {
            "src_num":1,
            "src_id_0":1378,
            "req_num_0":4,
            "passport":98765782321,
            "refer":"https://xianzhao.refer",
            "baidu_id":"9EE5CDEAA29D10B31F940C78234A447B9D",
            "general_trans_data":general_trans_data,
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                    "wnettype:2;ua:hewu_ua_11;" \
                    "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                    "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }

        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 7823)
        self.t.feedas.ModifyConfByCfmod("src_info",
                "src_infos[src_id=1378].product_type",
                "5")
        self.t.feedas.ModifyConfByCfmod("src_info",
                "src_infos[src_id=1378].gid",
                "7823")

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=7823].stra_desc[name=data_prepare]."\
                "plugin_desc[plugin_name=set_status].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=7823].stra_desc[name=data_prepare]."\
                "plugin_desc[plugin_name=set_status]."\
                "plugin_params.is_set_minbid", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=7823].stra_desc[name=data_prepare]."\
                "plugin_desc[plugin_name=set_status]."\
                "plugin_params.minbid", 20)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=7823].stra_desc[name=data_prepare]."\
                "plugin_desc[plugin_name=set_status]."\
                "plugin_params.is_set_bes_mingshi_minbid", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=7823].stra_desc[name=data_prepare]."\
                "plugin_desc[plugin_name=set_status]."\
                "plugin_params.bes_mingshi_minbid", 10)

        confdict = {
            "DYNC_notice_add_tu_appsid_fix": "1",
            "DYNC_iqiyi_mingshi_support": "1"}
        self.t.feedas.setConfsValue("switches", **confdict)

    def testIqiyiMinbid(self):
        """
        iqiyi minbid test
        """
        # set idea_ctrq dict stub
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":1, "ctrq":30000})
        idea_ctrq_dict.append(**{"idea_id":2, "ctrq":30000})
        idea_ctrq_dict.append(**{"idea_id":3, "ctrq":30000})
        idea_ctrq_dict.append(**{"idea_id":4, "ctrq":30000})
        idea_ctrq_dict.append(**{"idea_id":5, "ctrq":30000})
        idea_ctrq_dict.append(**{"idea_id":6, "ctrq":30000})
        self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)

         # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()

        update = [
                {"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 1, "idea_id": 1,\
                "bid": 300, "bid_type": 1, "ocpc_level":0, "ad_lib_src": 0},\

                {"user_id": 2, "plan_id": 2, "unit_id": 2, "winfo_id": 2, "idea_id": 2,\
                "bid": 300, "bid_type": 3, "ocpc_level":1, "ad_lib_src": 32},\

                {"user_id": 3, "plan_id": 3, "unit_id": 3, "winfo_id": 3, "idea_id": 3,\
                "bid": 300, "bid_type": 3, "ocpc_level":2, "ad_lib_src": 32},\

                {"user_id": 4, "plan_id": 4, "unit_id": 4, "winfo_id": 4, "idea_id": 4,\
                "bid": 300, "bid_type": 1, "ocpc_level":0, "ad_lib_src": 4},\

                {"user_id": 5, "plan_id": 5, "unit_id": 5, "winfo_id": 5, "idea_id": 5,\
                "bid": 300, "bid_type": 3, "ocpc_level":1, "ad_lib_src": 4},\

                {"user_id": 6, "plan_id": 6, "unit_id": 6, "winfo_id": 6, "idea_id": 6,\
                "bid": 300, "bid_type": 3, "ocpc_level":2, "ad_lib_src": 4},\
                ]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "DYNC_bes_mingshi_add_minbid and is_set_bes_mingshi_minbid is on"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "bes or iqiyi adv[3] ftype[32]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "bes or iqiyi adv[4] ftype[4]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "bes or iqiyi adv[5] ftype[4]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "bes or iqiyi adv[6] ftype[4]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "bes or iqiyi adv[2] ftype[32]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

