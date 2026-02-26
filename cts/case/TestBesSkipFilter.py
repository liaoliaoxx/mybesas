#!/usr/bin/env python
# -*- coding: utf-8 -*-
"""
@author: yuyang37
@copyright: Baidu Inc
@date: 2022.03.16
"""
from lib.feedasmodule.feedas_import import *
import time

class TestBesSkipFilter(FeedAsCase):
    """
    test bes skip filter
    """

    OWNER = "yuyang37"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """公用配置等可在这里写"""
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 44)
        self.t.feedas.ModifyConfByCfmod("src_info",
                "src_infos[src_id=1301].product_type",
                "5")
        self.t.feedas.ModifyConfByCfmod("src_info",
                "src_infos[src_id=1301].gid",
                "44")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=44].stra_desc[name=prepare]."\
                "plugin_desc[plugin_name=transfer_ratio]."\
                "plugin_params.transfer_ratio", 1.0)
        
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=44].stra_desc[name=filter]."\
                "plugin_desc[plugin_name=thr_filter].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=44].stra_desc[name=filter]."\
                "plugin_desc[plugin_name=thr_filter]."\
                "plugin_params.bes_appsid_skip_minbid_filter", "d09479c2,c757fe0a,d6396a13,f7c0cb76")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=44].stra_desc[name=filter]."\
                "plugin_desc[plugin_name=deeproiq_filter].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=44].stra_desc[name=filter]."\
                "plugin_desc[plugin_name=deeproiq_filter]."\
                "plugin_params.bes_appsid_skip_deeproiq_filter", "d09479c2,c757fe0a,d6396a13,f7c0cb76")

        confdict = {
            "DYNC_notice_add_tu_appsid_fix": "1",
            "DYNC_ocpc_feedback": "1",
            "DYNC_bes_shop_skip_minbid_filter": "1",
            "DYNC_bes_shop_skip_deeproiq_filter": "1",
            "DYNC_bes_appsid_entityid_filter": "1",
            "DYNC_get_enetity_id_from_proxy": "1"}

        self.t.feedas.setConfsValue("switches", **confdict)

    def test_bes_appsid_skip_minbid(self):
        """test_bes_appsid_skip_minbid"""

        # minbid 设置
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",\
                "gid_conf[gid=44].stra_desc[name=data_prepare]."\
                "plugin_desc[plugin_name=set_status].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",\
                "gid_conf[gid=44].stra_desc[name=data_prepare]."\
                "plugin_desc[plugin_name=set_status]."\
                "plugin_params.is_set_minbid", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",\
                "gid_conf[gid=44].stra_desc[name=data_prepare]."\
                "plugin_desc[plugin_name=set_status]."\
                "plugin_params.minbid", 2)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",\
                "gid_conf[gid=44].stra_desc[name=data_prepare]."\
                "plugin_desc[plugin_name=set_status]."\
                "plugin_params.bid_ratio", 1.0)

        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"refresh_count","value":"5"},' \
                '{"key":"app_sid", "value":"test_appsid"},' \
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
                    '{"key":"app_sid","value":"d09479c2"}]}]}'
        confdict = {
            "src_num":1,
            "src_id_0":1301,
            "req_num_0":4,
            "passport":987654421,
            "refer":"https://xianzhao.refer",
            "baidu_id":"9EE5CDEAA29D10B31F940C444A447B9D",
            "general_trans_data":general_trans_data,
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                    "wnettype:2;ua:hewu_ua_11;" \
                    "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                    "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 1,
                "idea_id": 1, "bid": 300, "bid": 300, "bid_type": 1},
                {"user_id": 2, "plan_id": 2, "unit_id": 2, "winfo_id": 2,
                    "idea_id": 2, "bid": 30, "bid": 30, "bid_type": 1},
		        {"user_id": 3, "plan_id": 3, "unit_id": 3, "winfo_id": 3,
                "idea_id": 3, "bid": 30, "bid": 30, "bid_type": 3, "ocpc_level":1},
                {"user_id": 4, "plan_id": 4, "unit_id": 4, "winfo_id": 4,
                "idea_id": 4, "bid": 220, "bid_type": 3, "ocpc_level":2,
                "ocpc_bid":15000, "roi_q_value":10000,},
                {"user_id": 5, "plan_id": 5, "unit_id": 5, "winfo_id": 5,
                "idea_id": 5, "bid": 220, "bid_type": 3, "ocpc_level":2,
                "ocpc_bid":15000, "roi_q_value":10000,}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "feedas: get params bes_appsid_skip_minbid[d09479c2,c757fe0a,d6396a13,f7c0cb76]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "feedas: appsid[d09479c2] in bes_appsid_skip_minbid, skip minbid filter"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_bes_appsid_skip_deeproiq(self):
        """test_bes_appsid_skip_deeproiq"""
        # minbid 设置
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",\
                "gid_conf[gid=44].stra_desc[name=data_prepare]."\
                "plugin_desc[plugin_name=set_status].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",\
                "gid_conf[gid=44].stra_desc[name=data_prepare]."\
                "plugin_desc[plugin_name=set_status]."\
                "plugin_params.is_set_minbid", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",\
                "gid_conf[gid=44].stra_desc[name=data_prepare]."\
                "plugin_desc[plugin_name=set_status]."\
                "plugin_params.minbid", 2)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",\
                "gid_conf[gid=44].stra_desc[name=data_prepare]."\
                "plugin_desc[plugin_name=set_status]."\
                "plugin_params.bid_ratio", 1.0)

        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"refresh_count","value":"5"},' \
                '{"key":"app_sid", "value":"test_appsid"},' \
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
                    '{"key":"app_sid","value":"d09479c2"}]}]}'
        confdict = {
            "src_num":1,
            "src_id_0":1301,
            "req_num_0":4,
            "passport":987654421,
            "refer":"https://xianzhao.refer",
            "baidu_id":"9EE5CDEAA29D10B31F940C444A447B9D",
            "general_trans_data":general_trans_data,
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                    "wnettype:2;ua:hewu_ua_11;" \
                    "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                    "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"entity_id": 1, "user_id": 11, "plan_id": 1, "unit_id": 1, "winfo_id": 1,
                "idea_id": 1, "bid": 300, "bid": 300, "bid_type": 1},
                {"entity_id": 2, "user_id": 22, "plan_id": 2, "unit_id": 2, "winfo_id": 2,
                    "idea_id": 2, "bid": 30, "bid": 30, "bid_type": 1},
		        {"entity_id": 3, "user_id": 33, "plan_id": 3, "unit_id": 3, "winfo_id": 3,
                "idea_id": 3, "bid": 30, "bid": 30, "bid_type": 3, "ocpc_level":1},
                {"entity_id": 4, "user_id": 44, "plan_id": 4, "unit_id": 4, "winfo_id": 4,
                "idea_id": 4, "bid": 220, "bid_type": 3, "ocpc_level":2,
                "ocpc_bid":15000, "roi_q_value":10000,},
                {"entity_id": 5, "user_id": 55, "plan_id": 5, "unit_id": 5, "winfo_id": 5,
                "idea_id": 5, "bid": 220, "bid_type": 3, "ocpc_level":2,
                "ocpc_bid":15000, "roi_q_value":10000,}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        bes_deeproiq_blacklist_dict = BesDeeproiqBlacklistDict()
        bes_deeproiq_blacklist_dict.append(**{"dim":1, "id":1})
        bes_deeproiq_blacklist_dict.append(**{"dim":2, "id": 22})
        bes_deeproiq_blacklist_dict.append(**{"dim":1, "id": 3})
        bes_deeproiq_blacklist_dict.append(**{"dim":2, "id": 44})
        self.t.feedas.setReloadFile(BesDeeproiqBlacklistDict, bes_deeproiq_blacklist_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "feedas: get params bes_appsid_skip_deeproiq[d09479c2,c757fe0a,d6396a13,f7c0cb76]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "feedas: appsid[d09479c2] in bes_appsid_skip_deeproiq, set is_skip_deeproiq_filter[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "feedas: hit bes_deeproiq_blacklist"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "feedas: customer not hit bes_deeproiq_blacklist, skip deeproiq filter"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_bes_appsid_entityid_filter(self):
        """test_bes_appsid_entityid_filter"""
        # minbid 设置

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",\
                "gid_conf[gid=44].stra_desc[name=data_prepare]."\
                "plugin_desc[plugin_name=set_status].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",\
                "gid_conf[gid=44].stra_desc[name=data_prepare]."\
                "plugin_desc[plugin_name=set_status]."\
                "plugin_params.is_set_minbid", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",\
                "gid_conf[gid=44].stra_desc[name=data_prepare]."\
                "plugin_desc[plugin_name=set_status]."\
                "plugin_params.minbid", 2)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",\
                "gid_conf[gid=44].stra_desc[name=data_prepare]."\
                "plugin_desc[plugin_name=set_status]."\
                "plugin_params.bid_ratio", 1.0)

        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"refresh_count","value":"5"},' \
                '{"key":"app_sid", "value":"ef4ad119"},' \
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
                    '{"key":"app_sid","value":"ef4ad119"}]}]}'
        confdict = {
            "src_num":1,
            "src_id_0":1301,
            "req_num_0":4,
            "passport":987654421,
            "refer":"https://xianzhao.refer",
            "baidu_id":"9EE5CDEAA29D10B31F940C444A447B9D",
            "general_trans_data":general_trans_data,
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                    "wnettype:2;ua:hewu_ua_11;" \
                    "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                    "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"entity_id": 428037823, "user_id": 11, "plan_id": 1, "unit_id": 1, "winfo_id": 1,
                "idea_id": 1, "bid": 300, "bid": 300, "bid_type": 1},
                {"entity_id": 428037823, "user_id": 22, "plan_id": 2, "unit_id": 2, "winfo_id": 2,
                    "idea_id": 2, "bid": 30, "bid": 30, "bid_type": 1},
		        {"entity_id": 428037823, "user_id": 33, "plan_id": 3, "unit_id": 3, "winfo_id": 3,
                "idea_id": 3, "bid": 30, "bid": 30, "bid_type": 3, "ocpc_level":1},
                {"entity_id": 428037823, "user_id": 44, "plan_id": 4, "unit_id": 4, "winfo_id": 4,
                "idea_id": 4, "bid": 220, "bid_type": 3, "ocpc_level":2,
                "ocpc_bid":15000, "roi_q_value":10000,},
                {"entity_id": 428037823, "user_id": 55, "plan_id": 5, "unit_id": 5, "winfo_id": 5,
                "idea_id": 5, "bid": 220, "bid_type": 3, "ocpc_level":2,
                "ocpc_bid":15000, "roi_q_value":10000,}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        bes_appsid_entityid_dict = BesAppsidEntityBlacklistDict()
        bes_appsid_entityid_dict.append(**{"appsid": "ef4ad119", "dim":1, "id":428037823})
        bes_appsid_entityid_dict.append(**{"appsid": "ef4ad119", "dim":2, "id":22})
        bes_appsid_entityid_dict.append(**{"appsid": "ef4ad119", "dim":2, "id":33})
        bes_appsid_entityid_dict.append(**{"appsid": "ef4ad119", "dim":2, "id":44})
        self.t.feedas.setReloadFile(BesAppsidEntityBlacklistDict, bes_appsid_entityid_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "feedas: appsid[ef4ad119] entityid[428037823] user_id[11] hit blacklist"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "feedas: appsid[ef4ad119] entityid[428037823] user_id[22] hit blacklist"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "feedas: appsid[ef4ad119] entityid[428037823] user_id[33] hit blacklist"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "feedas: appsid[ef4ad119] entityid[428037823] user_id[44] hit blacklist"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testBesTuIdeaFinalWhitelist_need(self):
        """testBesTuIdeaFinalWhitelist_need"""
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_tu_idea_final_whitelist", "1")

        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"refresh_count","value":"5"},' \
                '{"key":"app_sid", "value":"test_appsid"},' \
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
                    '{"key":"app_sid","value":"d09479c2"}]}]}'
        confdict = {
            "src_num":1,
            "src_id_0":1301,
            "req_num_0":4,
            "passport":987654421,
            "refer":"https://xianzhao.refer",
            "baidu_id":"9EE5CDEAA29D10B31F940C444A447B9D",
            "general_trans_data":general_trans_data,
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                    "wnettype:2;ua:hewu_ua_11;" \
                    "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                    "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()

        update = [{"idea_id":11, "winfo_id":11, "plan_id":11, "user_id":11},  # in whitelist
                  {"idea_id":12, "winfo_id":12, "plan_id":12, "user_id":12}, # not in whitelist
        ]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        # set bes_tu_idea_final_whitelist dict stub
        bes_tu_idea_final_whitelist = BesTuIdeaFinalWhitelist()
        bes_tu_idea_final_whitelist.append(**{"tu":"1301_tu", "idea_id":11})
        bes_tu_idea_final_whitelist.append(**{"tu":"1301_tu", "idea_id":0})
        self.t.feedas.setReloadFile(BesTuIdeaFinalWhitelist, bes_tu_idea_final_whitelist)


        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "tu[1301_tu] idea_id[12] need precheck but not in whitelist"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testBesTuIdeaFinalWhitelist_not_need(self):
        """testBesTuIdeaFinalWhitelist_not_need"""
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_tu_idea_final_whitelist", "1")

        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"refresh_count","value":"5"},' \
                '{"key":"app_sid", "value":"test_appsid"},' \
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
                    '{"key":"app_sid","value":"d09479c2"}]}]}'
        confdict = {
            "src_num":1,
            "src_id_0":1301,
            "req_num_0":4,
            "passport":987654421,
            "refer":"https://xianzhao.refer",
            "baidu_id":"9EE5CDEAA29D10B31F940C444A447B9D",
            "general_trans_data":general_trans_data,
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                    "wnettype:2;ua:hewu_ua_11;" \
                    "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                    "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()

        update = [{"idea_id":11, "winfo_id":11, "plan_id":11, "user_id":11},  # in whitelist
                  {"idea_id":12, "winfo_id":12, "plan_id":12, "user_id":12}, # not in whitelist
        ]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "tu[1301_tu] idea_id[11] need precheck but not in whitelist"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "tu[1301_tu] idea_id[12] need precheck but not in whitelist"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))

    def testBesAppsidIdeaFinalWhitelist_need(self):
        """testBesAppsidIdeaFinalWhitelist_need"""
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_appsid_idea_final_whitelist", "1")

        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"refresh_count","value":"5"},' \
                '{"key":"app_sid", "value":"test_appsid"},' \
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
                    '{"key":"app_sid","value":"d09479c2"}]}]}'
        confdict = {
            "src_num":1,
            "src_id_0":1301,
            "req_num_0":4,
            "passport":987654421,
            "refer":"https://xianzhao.refer",
            "baidu_id":"9EE5CDEAA29D10B31F940C444A447B9D",
            "general_trans_data":general_trans_data,
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                    "wnettype:2;ua:hewu_ua_11;" \
                    "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                    "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()

        update = [{"idea_id":11, "winfo_id":11, "plan_id":11, "user_id":11},  # in whitelist
                  {"idea_id":12, "winfo_id":12, "plan_id":12, "user_id":12}, # not in whitelist
        ]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        # set bes_tu_idea_final_whitelist dict stub
        bes_tu_idea_final_whitelist = BesTuIdeaFinalWhitelist()
        bes_tu_idea_final_whitelist.append(**{"tu":"d09479c2", "idea_id":11})
        bes_tu_idea_final_whitelist.append(**{"tu":"d09479c2", "idea_id":0})
        self.t.feedas.setReloadFile(BesTuIdeaFinalWhitelist, bes_tu_idea_final_whitelist)


        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "app_sid[d09479c2] idea_id[12] need precheck but not in whitelist"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))