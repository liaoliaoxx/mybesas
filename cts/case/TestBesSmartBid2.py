#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: mengyuwei
@copyright: Baidu Inc
@date: 2018.05.28
"""
from lib.feedasmodule.feedas_import import *
import time

class TestBesSmartBidCase(FeedAsCase):
    """
    bes smart bid
    """

    OWNER = "mengyuwei"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = ['testBesSmartBid_11']

    def setUp(self):
        """公用配置等可在这里写"""

        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"refresh_count","value":"5"},' \
                '{"key":"app_sid", "value":"test_appsid"},' \
                '{"key":"tu", "value":"test_tu"}, {"key": "fenrun_1288", "value_list":[' \
                    '{"key":"wi","value":"1288_wi"},' \
                    '{"key":"fn","value":"1288_fn"},' \
                    '{"key":"ctk","value":"1288_ctk"},' \
                    '{"key":"tu","value":"1288_tu"},' \
                    '{"key":"adclass", "value":"1288_adclass"},' \
                    '{"key":"tm","value":"1288_tm"},' \
                    '{"key":"acid","value":"1288_acid"},' \
                    '{"key":"sdk_v","value":"1288_sdkv"},' \
                    '{"key":"ssp","value":"1288_ssp"},' \
                    '{"key":"td","value":"1288_td"},' \
                    '{"key":"ch","value":"1288_ch"},' \
                    '{"key":"nttp","value":"1288_nttp"},' \
                    '{"key":"app_sid","value":"1288_appsid"}]}]}'
        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":4,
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

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 43)
        self.t.feedas.ModifyConfByCfmod("src_info",
                "src_infos[src_id=1288].product_type",
                "5")
        self.t.feedas.ModifyConfByCfmod("src_info",
                "src_infos[src_id=1288].gid",
                "43")

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=smart_bid]." \
                "plugin_desc[plugin_name=bes_smart_bid].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]." \
                "plugin_desc[plugin_name=calc_vcg_price].alive", 1)

        # transfer_ratio的设置, 和bes线上配置保持一致
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]."\
                "plugin_desc[plugin_name=transfer_ratio]."\
                "plugin_params.cpm_ue_thresh", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]."\
                "plugin_desc[plugin_name=transfer_ratio]."\
                "plugin_params.transfer_ratio", 1.0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]."\
                "plugin_desc[plugin_name=transfer_ratio]."\
                "plugin_params.wctr", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]."\
                "plugin_desc[plugin_name=transfer_ratio]."\
                "plugin_params.multarget_ctr_ctrq_sort_t", 1.0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]."\
                "plugin_desc[plugin_name=transfer_ratio]."\
                "plugin_params.multarget_clkq_ctrq_sort_t", 1.0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]."\
                "plugin_desc[plugin_name=transfer_ratio]."\
                "plugin_params.wclkq", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]."\
                "plugin_desc[plugin_name=transfer_ratio]."\
                "plugin_params.clkq_sort_t", 1.0)


        confdict = {
            "DYNC_notice_add_tu_appsid_fix": "1"
            }
        self.t.feedas.setConfsValue("switches", **confdict)

    def testBesSmartBid_11(self):
        """when bes_minbid_fix is on but params->is_set_bes_minbid_pass is 1, bes_smart_bid-> bid_ratio < 1.0, minbid not filter adv"""
        # minbid 设置
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",\
                "gid_conf[gid=43].stra_desc[name=data_prepare]."\
                "plugin_desc[plugin_name=set_status].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",\
                "gid_conf[gid=43].stra_desc[name=data_prepare]."\
                "plugin_desc[plugin_name=set_status]."\
                "plugin_params.is_set_minbid", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",\
                "gid_conf[gid=43].stra_desc[name=data_prepare]."\
                "plugin_desc[plugin_name=set_status]."\
                "plugin_params.minbid", 30)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",\
                "gid_conf[gid=43].stra_desc[name=data_prepare]."\
                "plugin_desc[plugin_name=set_status]."\
                "plugin_params.bid_ratio", 1.0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=filter]."\
                "plugin_desc[plugin_name=thr_filter].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=filter]."\
                "plugin_desc[plugin_name=thr_filter]."\
                 "plugin_params.is_set_bes_minbid_pass", 1)

        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"refresh_count","value":"5"},' \
                '{"key":"app_sid", "value":"test_appsid"},' \
                '{"key":"tu", "value":"test_tu"}, {"key": "fenrun_1288", "value_list":[' \
                    '{"key":"wi","value":"1288_wi"},' \
                    '{"key":"fn","value":"1288_fn"},' \
                    '{"key":"ctk","value":"1288_ctk"},' \
                    '{"key":"tu","value":"1288_tu"},' \
                    '{"key":"adclass", "value":"1288_adclass"},' \
                    '{"key":"tm","value":"1288_tm"},' \
                    '{"key":"acid","value":"1288_acid"},' \
                    '{"key":"sdk_v","value":"1288_sdkv"},' \
                    '{"key":"ssp","value":"1288_ssp"},' \
                    '{"key":"td","value":"1288_td"},' \
                    '{"key":"ch","value":"1288_ch"},' \
                    '{"key":"nttp","value":"1288_nttp"},' \
                    '{"key":"app_sid","value":"1288_appsid"}]}]}'
        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":4,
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

        bes_smart_bid_dict = BesSmartBidDict()
        bes_smart_bid_dict.append(**{"cmatch":700, "app_sid":"1288_appsid",
            "tu":"1288_tu", "bid_ratio":0.9})
        bes_smart_bid_dict.append(**{"cmatch":700, "app_sid":"1288_appsid",
            "tu":"0", "bid_ratio":0.8})
        bes_smart_bid_dict.append(**{"cmatch":700, "app_sid":"0",
            "tu":"0", "bid_ratio":0.7})
        self.t.feedas.setReloadFile(BesSmartBidDict, bes_smart_bid_dict)

        # set idea_ctrq dict stub
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":1, "ctrq":35000})
        idea_ctrq_dict.append(**{"idea_id":2, "ctrq":35000})
        idea_ctrq_dict.append(**{"idea_id":3, "ctrq":30000})
        idea_ctrq_dict.append(**{"idea_id":4, "ctrq":30000})
        self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)

         # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 1,
                "idea_id": 1, "bid": 300, "bid_type": 1},
                {"user_id": 2, "plan_id": 2, "unit_id": 2, "winfo_id": 2,
                "idea_id": 2, "bid": 200, "bid_type": 1},
                {"user_id": 3, "plan_id": 3, "unit_id": 3, "winfo_id": 3,
                "idea_id": 3, "bid": 30, "bid_type": 1},
                {"user_id": 4, "plan_id": 4, "unit_id": 4, "winfo_id": 4,
                "idea_id": 4, "bid": 30, "bid_type": 1},]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "bes smart bid, cmatch[700] app_sid[1288_appsid] tu[1288_tu]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "bes_smart_bid seek cmatch, app_sid, tu, adv[1], bid_ratio[0.900000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[1] before bes_smart_bid bid[300], bid_ratio[1.000000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[1] after bes_smart_bid bid[270], bid_ratio[0.900000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[1] src_id[1288] bid[270] minbid[30]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[1], bes_minbid_fix and is_set_bes_minbid_pass is open"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[1],bid[270],minbid[30],bid_ratio[0.900000],bes_minbid_pass_flag[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[1], bes_minbid_pass_flag[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "filter into adv[1] src_id[1288] for bid[270] < minbid[30]"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "bes_smart_bid seek cmatch, app_sid, tu, adv[2], bid_ratio[0.900000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[2] before bes_smart_bid bid[200], bid_ratio[1.000000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[2] after bes_smart_bid bid[180], bid_ratio[0.900000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[2] src_id[1288] bid[180] minbid[30]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[2], bes_minbid_fix and is_set_bes_minbid_pass is open"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[2],bid[180],minbid[30],bid_ratio[0.900000],bes_minbid_pass_flag[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[2], bes_minbid_pass_flag[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "filter into adv[2] src_id[1288] for bid[180] < minbid[30]"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "bes_smart_bid seek cmatch, app_sid, tu, adv[3], bid_ratio[0.900000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[3] before bes_smart_bid bid[30], bid_ratio[1.000000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[3] after bes_smart_bid bid[27], bid_ratio[0.900000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[3] src_id[1288] bid[27] minbid[30]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[3], bes_minbid_fix and is_set_bes_minbid_pass is open"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[3],bid[27],minbid[30],bid_ratio[0.900000],bes_minbid_pass_flag[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[3], bes_minbid_pass_flag[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "filter into adv[3] src_id[1288] for bid[27] < minbid[30]"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "bes_smart_bid seek cmatch, app_sid, tu, adv[4], bid_ratio[0.900000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[4] before bes_smart_bid bid[30], bid_ratio[1.000000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[4] after bes_smart_bid bid[27], bid_ratio[0.900000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[4] src_id[1288] bid[27] minbid[30]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[4], bes_minbid_fix and is_set_bes_minbid_pass is open"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[4],bid[27],minbid[30],bid_ratio[0.900000],bes_minbid_pass_flag[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[4], bes_minbid_pass_flag[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "filter into adv[4] src_id[1288] for bid[27] < minbid[30]"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))

