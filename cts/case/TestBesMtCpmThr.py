#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: liupeisen
@copyright: Baidu Inc
@date: 2020.02.15
"""
from lib.feedasmodule.feedas_import import *
import time

class TestBesCtrCpmThrCase(FeedAsCase):
    """
    bes mt cpm thr
    """

    OWNER = "liupeisen"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """公用配置等可在这里写"""

        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"refresh_count","value":"5"}, {"key":"app_sid", "value":"test_appsid"},' \
                '{"key":"tu", "value":"test_tu"}, {"key": "fenrun_1301", "value_list":[' \
                    '{"key":"wi","value":"1301_wi"},' \
                    '{"key":"fn","value":"1301_fn"},' \
                    '{"key":"ctk","value":"1301_ctk"},' \
                    '{"key":"tu","value":"1301_tu"},' \
                    '{"key":"adclass", "value":"1301_adclass"},' \
                    '{"key":"tm","value":"1301_tm"},' \
                    '{"key":"acid","value":"1301_acid"},' \
                    '{"key":"sdk_v","value":"1301_sdkv"},' \
                    '{"key":"ssp","value":"1301_ssp"},' \
                    '{"key":"td","value":"1301_td"},' \
                    '{"key":"ch","value":"1301_ch"},' \
                    '{"key":"nttp","value":"1301_nttp"},' \
                    '{"key":"app_sid","value":"1301_appsid"}]}]}'
        confdict = {
            "src_num":1,
            "src_id_0":1301,
            "req_num_0":3,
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
        
        self.t.feedas.DeleteConfByCfmod("strategy_plugin", "gid_conf[gid=1]."\
                                        "stra_desc[name=filter]."\
                                        "plugin_desc[plugin_name=thr_filter]."\
                                        "plugin_params.match_type_params[-1]")
        self.t.feedas.DeleteConfByCfmod("strategy_plugin", "gid_conf[gid=1]."\
                                        "stra_desc[name=filter]."\
                                        "plugin_desc[plugin_name=thr_filter]."\
                                        "plugin_params.match_type_params[-1]")
        self.t.feedas.DeleteConfByCfmod("strategy_plugin", "gid_conf[gid=1]."\
                                        "stra_desc[name=filter]."\
                                        "plugin_desc[plugin_name=thr_filter]."\
                                        "plugin_params.match_type_params[-1]")

        confdict = {"DYNC_set_bda_nodiff_dtime":"1",
                    "DYNC_bes_ctr_cpm_thr":"1",
                    "DYNC_notice_add_tu_appsid_fix": "1",
                    "DYNC_bes_smart_bid_fix": "1"}
        self.t.feedas.setConfsValue("switches", **confdict)
        
        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"idea_id":51, "winfo_id":51, "user_id":51, "bid":9, \
                    "match_type":1, "q_authentic":1, "mt_id":3177, "ori_mt_id":3177}, \
                  {"idea_id":52, "winfo_id":52, "user_id":52, "bid":9, \
                    "match_type":2, "q_authentic":0, "mt_id":16518, "ori_mt_id":16518}, \
                  {"idea_id":53, "winfo_id":53, "user_id":53, "bid":12, \
                    "match_type":3, "q_authentic":1, "mt_id":16518, "ori_mt_id":16518}, \
                  {"idea_id":54, "winfo_id":54, "user_id":54, "bid":10, \
                    "match_type":4, "q_authentic":1, "mt_id":16518, "ori_mt_id":16518}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        # set idea_ctrq dict stub
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":51, "ctrq":10})
        idea_ctrq_dict.append(**{"idea_id":52, "ctrq":10})  # for MINBID_PRICE=5
        idea_ctrq_dict.append(**{"idea_id":53, "ctrq":10})
        idea_ctrq_dict.append(**{"idea_id":54, "ctrq":500})
        self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)

    def testBesCtrCpmFilter(self):
        """test BesCtrCpmFilter"""

        #test seek with <cmatch, app_sid>
        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"refresh_count","value":"5"},' \
                '{"key": "fenrun_1301", "value_list":[' \
                    '{"key":"wi","value":"1301_wi"},' \
                    '{"key":"fn","value":"1301_fn"},' \
                    '{"key":"ctk","value":"1301_ctk"},' \
                    '{"key":"tu","value":"1301_tu_2"},' \
                    '{"key":"adclass", "value":"1301_adclass"},' \
                    '{"key":"tm","value":"1301_tm"},' \
                    '{"key":"acid","value":"1301_acid"},' \
                    '{"key":"sdk_v","value":"1301_sdkv"},' \
                    '{"key":"ssp","value":"1301_ssp"},' \
                    '{"key":"td","value":"1301_td"},' \
                    '{"key":"ch","value":"1301_ch"},' \
                    '{"key":"nttp","value":"1301_nttp"},' \
                    '{"key":"app_sid","value":"1301_appsid"}]}]}'
        confdict = {
            "src_num":1,
            "src_id_0":1301,
            "req_num_0":3,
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

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "mt_cpm_thr_filter start"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes_mt_cpm_thr seek tu, video_cpm_thr[15.0], pic_cpm_thr[6.0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "delete adv[51], reason[188]"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "delete adv[52], reason[188]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "delete adv[53], reason[188]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "delete adv[54], reason[188]"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
