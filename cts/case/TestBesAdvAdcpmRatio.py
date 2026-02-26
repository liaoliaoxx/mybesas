#!/usr/bin/env python
# -*- coding: utf-8 -*-
"""
@author: zhaotao03
@copyright: Baidu Inc
@date: 2022
"""
from lib.feedasmodule.feedas_import import *
import time

class TestBesAdvAdcpmRatio(FeedAsCase):
    """
    bes_adv_adcpm_ratio
    """

    OWNER = "zhaotao03"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []
    
    def setUp(self):
        """common settings"""
        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"fc_mt_whitelist_new","value_list":[' \
                '{"key":"mt_id_1", "value":"3177"},' \
                '{"key":"mt_id_2", "value":"3177"}]},'\
                '{"key":"refresh_count","value":"5"},' \
                '{"key":"app_sid", "value":"test_appsid"},' \
                '{"key": "enable_bidding_adcpm", "value": "1"},' \
                '{"key": "bidding_adcpm_ratio", "value": "0.8"},' \
                '{"key":"tu", "value":"test_tu"}, {"key": "fenrun_1301", "value_list":[' \
                    '{"key":"wi","value":"1301_wi"},' \
                    '{"key":"fn","value":"1301_fn"},' \
                    '{"key":"ctk","value":"1301_ctk"},' \
                    '{"key":"tu","value":"1301_tu_id"},' \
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
            "bes_level":6,
            "req_num_0":1,
            "passport":987654321,
            "refer":"https://real.refer",
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                    "wnettype:2;ua:hewu_ua_11;" \
                    "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                    "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        confdict = {
            "DYNC_component_mt":"1",
            "DYNC_enable_novel_bid_layer":"1",
            "DYNC_calc_ad_cpm": "1",
            "DYNC_ad_cpm_layer_fix": "1",
            "DYNC_novel_bid_layer_new": "1",
            "DYNC_get_pic_size_from_feedbs_res":"1",
            "DYNC_feedbes_roiq": "1",
            "DYNC_is_set_ad_cpm_ratio_notice":"1",
            "DYNC_proctect_ad_cpm_by_mincpm":"1",
            "DYNC_proctect_ad_cpm_by_mincpm_fix": "1",
            "DYNC_bes_proctect_ad_cpm":"1",
            "DYNC_bes_mingtou_adjust_ratio":"1",
            "DYNC_adjust_ad_cpm_cmatch_user_id":"1",
            "DYNC_bes_third_adx_adcpm_ratio":"1",
            "DYNC_bes_third_adx_calc_cpm_by_bid":"1",
            }
        self.t.feedas.setConfsValue("switches", **confdict)
        #self.t.feedas.ModifyConfByCfmod("global_params", "bes_third_adx_srcids", "1301,1288")
        #self.t.feedas.ModifyConfByCfmod("global_params", "bes_third_adx_appsids", "1301_appsid")

        self.t.feedas.setGflag("feedbes_roiq")
        #self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 44)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1301].gid", 44)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1301].product_type", 5)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "src_id_conf[1].src_id", \
                1301)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=44].stra_desc[name=price]." \
                "plugin_desc[plugin_name=calc_vcg_price].alive", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
                 "gid_conf[gid=44].stra_desc[name=data_prepare]" \
                 ".plugin_desc[plugin_name=set_status].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "src_id_conf[src_id=1301].stra_desc[name=price]." \
                "plugin_desc[plugin_name=calc_gsp_bes].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "src_id_conf[src_id=1301].stra_desc[name=price]." \
                "plugin_desc[plugin_name=calc_gsp_bes].plugin_params.is_use_cpm_thr_price", "1")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
                "src_id_conf[src_id=1301].stra_desc[name=truncate]" \
                ".plugin_desc[plugin_name=default_show_control].alive", 1)

        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":1, "ctrq":200000})
        idea_ctrq_dict.append(**{"idea_id":2, "ctrq":200000})
        idea_ctrq_dict.append(**{"idea_id":3, "ctrq":200000})
        self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)

        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id":1, "unit_id": 11, "idea_id": 1, "ad_lib_src": 1, "bid":300, 'bid_type':3},
                {"user_id":2, "unit_id": 22, "idea_id": 2, "ad_lib_src": 2, "bid":400, 'bid_type':3 },
                {"user_id":3, "unit_id": 33, "idea_id": 3, "ad_lib_src": 3, "bid":500, 'bid_type':3},
                {"user_id":4, "unit_id": 44, "idea_id": 4, "ad_lib_src": 4, "bid":40, 'bid_type':1}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

    def test_bes_adv_adcpm_ratio(self):
        """bes_adv_adcpm_ratio"""
        confdict = {
            "DYNC_bes_adv_adcpm_ratio_switch":"1",
            "DYNC_enable_adcpm_flow_type":"1",
            "DYNC_enable_bes_tu_type_asp_log":"1",
            }
        self.t.feedas.setConfsValue("switches", **confdict)
        bes_adv_adcpm_ratio = BesAdvAdcpmRatio()
        bes_adv_adcpm_ratio.append(**{"app_sid":"1301_appsid",
            "tu":"*", "ad_cpm_ratio":0.6})
        self.t.feedas.setReloadFile(BesAdvAdcpmRatio, bes_adv_adcpm_ratio)
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "get bidding tu[*] app_sid[1301_appsid] for ad_cpm_ratio[0.60]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "app_sid[1301_appsid] flow_type[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "im_res_print:bes_tu_type[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_bes_adv_adcpm_ratio1(self):
        """bes_adv_adcpm_ratio1"""
        confdict = {
            "DYNC_bes_adv_adcpm_ratio_switch":"1",
            "DYNC_enable_adcpm_flow_type":"1",
            "DYNC_enable_bes_tu_type_asp_log":"1",
            "DYNC_bidding_adcpm_ratio":"1",
            "DYNC_enable_bidding_adcpm":"1",
            "DYNC_enable_trans_adv_adcpm_ratio":"1",
            }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "parse enable_bidding_adcpm is [1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "parse bidding_adcpm_ratio is [0.80]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get bidding tu[1301_tu_id] app_sid[1301_appsid] for ad_cpm_ratio[0.80]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "app_sid[1301_appsid] tu[1301_tu_id] flow_type[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "im_res_print:bes_tu_type[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[3] ad_cpm_ratio[0.800000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

