#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: wuliang09
@copyright: Baidu Inc
@date: 2020.07.29
"""
from lib.feedasmodule.feedas_import import *
import time

class TestBesThirdAdxCalcCpmByBid(FeedAsCase):
    """
    bes_third_adx_calc_cpm_by_bid
    """

    OWNER = "wuliang09"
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
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_third_adx_srcids", "1301,1288")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_third_adx_appsids", "1301_appsid")
        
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
       
    def test_bes_third_adx_adcpm_ratio(self):
        """bes_third_adx_adcpm_ratio"""
        bes_third_adx_adcpm_ratio = BesThirdAdxAdcpmRatio()
        bes_third_adx_adcpm_ratio.append(**{"app_sid":"1301_appsid",
            "tu":"*", "ad_cpm_ratio":0.6})
        self.t.feedas.setReloadFile(BesThirdAdxAdcpmRatio, bes_third_adx_adcpm_ratio)
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "get tu[*] app_sid[1301_appsid] for ad_cpm_ratio[0.60]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_bes_third_adx_calc_cpm_by_bid(self):
        """bes_third_adx_calc_cpm_by_bid"""
        bes_third_adx_price_bid_ratio = BesThirdAdxPriceBidRatio()
        bes_third_adx_price_bid_ratio.append(**{"src_id":1301, "app_sid":"1301_appsid",
            "tu":"*", "userid":0, "ad_price_bid_ratio":0.6})
        bes_third_adx_price_bid_ratio.append(**{"src_id":1301, "app_sid":"1301_appsid",
            "tu":"*", "userid":2, "ad_price_bid_ratio":0.8})
        self.t.feedas.setReloadFile(BesThirdAdxPriceBidRatio, bes_third_adx_price_bid_ratio)
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "seek src_id[1301] app_sid[1301_appsid] tu[*] userid[0] for ad_price_bid_ratio[0.60]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "seek src_id[1301] app_sid[1301_appsid] tu[*] userid[2] for ad_price_bid_ratio[0.80]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ad ideaid=3 bid=500 price=400 adv_price_bid_ratio=0.60"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "final gsp_price: winfoid=3 rank=0 minbid=5 price=400"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "not_cpm_bid: adv[3] bid[500] ctrq[238095]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "calc adv[3] final_ad_cpm[119047500] by bid [500]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_bes_third_adx_price_bidratio_new(self):
        """test_bes_third_adx_price_bidratio_new"""
        confdict = {
            "DYNC_component_mt": "1",
            "DYNC_enable_novel_bid_layer": "1",
            "DYNC_calc_ad_cpm": "1",
            "DYNC_ad_cpm_layer_fix": "1",
            "DYNC_novel_bid_layer_new": "1",
            "DYNC_get_pic_size_from_feedbs_res": "1",
            "DYNC_feedbes_roiq": "1",
            "DYNC_is_set_ad_cpm_ratio_notice": "1",
            "DYNC_proctect_ad_cpm_by_mincpm": "1",
            "DYNC_proctect_ad_cpm_by_mincpm_fix": "1",
            "DYNC_bes_proctect_ad_cpm": "1",
            "DYNC_bes_mingtou_adjust_ratio": "1",
            "DYNC_adjust_ad_cpm_cmatch_user_id": "1",
            "DYNC_bes_third_adx_adcpm_ratio": "1",
            "DYNC_bes_third_adx_calc_cpm_by_bid": "1",
            "DYNC_bes_third_adx_update": "1",
            "DYNC_bes_third_adx_update_fix": "1",
            "DYNC_bes_third_adx_update_fix_log": "1",
            "DYNC_bes_third_adx_update_fix_notice": "1",
            "DYNC_bes_media_info": "1",
            "DYNC_bes_third_adx_update_fix_ratio": "1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        bes_third_adx_price_bid_ratio_new = BesThirdAdxPriceBidRatioNew()
        bes_third_adx_price_bid_ratio_new.append(**{
            "bid_type": 3, "src_id": 1301, "app_sid": "1301_appsid",
            "tu": "1301_tu_id", "userid": 1, "select_coe": 1, "ad_price_bid_coe": 0.6})
        bes_third_adx_price_bid_ratio_new.append(**{
            "bid_type": 3, "src_id": 1301, "app_sid": "1301_appsid",
            "tu": "1301_tu_id", "userid": 0, "select_coe": 1, "ad_price_bid_coe": 0.78})
        bes_third_adx_price_bid_ratio_new.append(**{
            "bid_type": 3, "src_id": 1301, "app_sid": "*",
            "tu": "*", "userid": 0, "select_coe": 2, "ad_price_bid_coe": 1.6})
        self.t.feedas.setReloadFile(BesThirdAdxPriceBidRatioNew, bes_third_adx_price_bid_ratio_new)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "bes_third_adx_update: set_bes_third_adx_price_bid_ratio"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes_third_adx_update_fix: adx_price_bid_ratio[0.00]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "seek bid_type[3] src_id[1301] app_sid[1301_appsid] " \
                  "tu[1301_tu_id] userid[1] 1 adx_price_bid_ratio[0.60]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes_third_adx_update: ad ideaid=1 bid=300 price=20 " \
                  "adv_price_bid_ratio_adjust=1.60 adv_price_bid_ratio=0.60"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes_third_adx_update: cur_adv->price=288"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "seek bid_type[3] src_id[1301] app_sid[1301_appsid] " \
                  "tu[1301_tu_id] userid[0] 1 adx_price_bid_ratio[0.78]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "seek bid_type[3] src_id[1301] app_sid[*] " \
                  "tu[*] userid[0] 2 adx_price_bid_ratio[1.60]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes_third_adx_update: ad ideaid=2 bid=400 price=300 " \
                  "adv_price_bid_ratio_adjust=1.60 adv_price_bid_ratio=0.78"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes_third_adx_update: cur_adv->price=499 "
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes_third_adx_update: ad ideaid=3 bid=500 price=400 " \
                  "adv_price_bid_ratio_adjust=1.60 adv_price_bid_ratio=0.78"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes_third_adx_update: cur_adv->price=640 "
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_bes_third_adx_price_bidratio_new_fix_nothit(self):
        """test_bes_third_adx_price_bidratio_new_fix_nothit"""
        confdict = {
            "DYNC_component_mt": "1",
            "DYNC_enable_novel_bid_layer": "1",
            "DYNC_calc_ad_cpm": "1",
            "DYNC_ad_cpm_layer_fix": "1",
            "DYNC_novel_bid_layer_new": "1",
            "DYNC_get_pic_size_from_feedbs_res": "1",
            "DYNC_feedbes_roiq": "1",
            "DYNC_is_set_ad_cpm_ratio_notice": "1",
            "DYNC_proctect_ad_cpm_by_mincpm": "1",
            "DYNC_proctect_ad_cpm_by_mincpm_fix": "1",
            "DYNC_bes_proctect_ad_cpm": "1",
            "DYNC_bes_mingtou_adjust_ratio": "1",
            "DYNC_adjust_ad_cpm_cmatch_user_id": "1",
            "DYNC_bes_third_adx_adcpm_ratio": "1",
            "DYNC_bes_third_adx_calc_cpm_by_bid": "1",
            "DYNC_bes_third_adx_update": "1",
            "DYNC_bes_third_adx_update_fix": "1",
            "DYNC_bes_third_adx_update_fix_log": "1",
            "DYNC_bes_third_adx_update_fix_notice": "1",
            "DYNC_bes_third_adx_update_fix_ratio": "1",
            "DYNC_bes_media_info": "1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        bes_third_adx_price_bid_ratio_new = BesThirdAdxPriceBidRatioNew()
        bes_third_adx_price_bid_ratio_new.append(**{
            "bid_type": 3, "src_id": 1301, "app_sid": "1301_appsid",
            "tu": "1301_tu_id", "userid": 1, "select_coe": 1, "ad_price_bid_coe": 0.6})
        self.t.feedas.setReloadFile(BesThirdAdxPriceBidRatioNew, bes_third_adx_price_bid_ratio_new)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "bes_third_adx_update: set_bes_third_adx_price_bid_ratio"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes_third_adx_update_fix: adx_price_bid_ratio[0.00]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "seek bid_type[3] src_id[1301] app_sid[1301_appsid] " \
                  "tu[1301_tu_id] userid[1] 1 adx_price_bid_ratio[0.60]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes_third_adx_update: ad ideaid=1 bid=300 price=20 " \
                  "adv_price_bid_ratio_adjust=1.00 adv_price_bid_ratio=0.60"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "bes_third_adx_update: ad ideaid=3 bid=500 price=400 " \
                  "adv_price_bid_ratio_adjust=1.00 adv_price_bid_ratio=0.00"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes_third_adx_update: cur_adv->price=400"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes_third_adx_update: ad ideaid=2 bid=400 price=300 " \
                  "adv_price_bid_ratio_adjust=1.00 adv_price_bid_ratio=0.00"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes_third_adx_update: cur_adv->price=300"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

