#!/usr/bin/env python
# -*- coding:gbk -*-
"""
@author: zhangshiyang02
@copyright:Baidu Inc
@date: 2019.11.20
"""
from lib.feedasmodule.feedas_import import *
class TestBesProtectAdcpm(FeedAsCase):
    """
    test bes_proctect_ad_cpm
    """
    OWNER = "zhangshiyang02"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []
    def setUp(self):
        """ conf """
        confdict = {"DYNC_calc_ad_cpm": "1",
                    "DYNC_bes_proctect_ad_cpm": "1",
                    "DYNC_bs_req_add_tu_appsid": "1",
                    "DYNC_protect_ad_cpm_by_maxcpm": "1"
                    }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].product_type", "5")
        self.t.feedas.ModifyConfByCfmod("show_control_exp", \
                                        "show_src_exp_conf[src_id=1288].exper[exper_id=0]" \
                                        ".truncate_num", 6)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "src_id_conf[1].src_id", 1288)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
                                        "src_id_conf[src_id=1288].stra_desc[name=truncate]" \
                                        ".plugin_desc[plugin_name=default_show_control].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
                                        "gid_conf[gid=1].stra_desc[name=data_prepare]" \
                                        ".plugin_desc[plugin_name=set_status].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
                                        "gid_conf[gid=1].stra_desc[name=data_prepare]" \
                                        ".plugin_desc[plugin_name=set_status]" \
                                        ".plugin_params.is_set_src_id_priority", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
                                        "gid_conf[gid=1].stra_desc[name=data_prepare]" \
                                        ".plugin_desc[plugin_name=set_status]" \
                                        ".plugin_params.src_id_priority_list", '1288')
        # set idea_ctrq dict stub
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id": 1, "ctrq": 1})
        idea_ctrq_dict.append(**{"idea_id": 2, "ctrq": 2})
        self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)
    def testProtectMaxAdcpm(self):
        """
        test adcpm higher than max_cpm.
        """
        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                             '{"key":"refresh_count","value":"5"},' \
                             '{"key":"min_cpm", "value":"0"},' \
                             '{"key":"fenrun_1288","value_list":[' \
                             '{"key":"wi","value":"1288_wi"},' \
                             '{"key":"fn","value":"1288_fn"},' \
                             '{"key":"ctk","value":"1288_ctk"},' \
                             '{"key":"tu","value":"1288_tu"},' \
                             '{"key":"adclass","value":"1288_adclass"},' \
                             '{"key":"tm","value":"1288_tm"},' \
                             '{"key":"acid","value":"1288_acid"},' \
                             '{"key":"sdk_v","value":"1288_sdkv"},' \
                             '{"key":"ssp","value":"1288_ssp"},' \
                             '{"key":"td","value":"1288_td"},' \
                             '{"key":"ch","value":"1288_ch"},' \
                             '{"key":"nttp","value":"1288_nttp"},' \
                             '{"key":"app_sid","value":"1288_appsid"}]}]}'
        confdict = {"src_num": 1,
                    "src_id_0": 1288,
                    "req_num_0": 3,
                    "passport": 987654321,
                    "refer": "https://xianzhao.refer",
                    "baidu_id": "9EE5CDEAA29D10B31F940C434A447B9D",
                    "general_trans_data": general_trans_data,
                    "req_print": "wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                                 "wnettype:2;ua:hewu_ua_11;" \
                                 "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                                 "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        bes_media_max_cpm_dict = BesMediaMaxCpmDict();
        bes_media_max_cpm_dict.append(**{"appsid": "1288_appsid", "tu": "1288_tu", "max_adcpm": 2})
        self.t.feedas.setReloadFile(BesMediaMaxCpmDict, bes_media_max_cpm_dict)
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "app_sid[1288_appsid] tu[1288_tu] hit bes_media_max_cpm_dict"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "before adjust ad_cpm[5]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "after adjust ad_cpm[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
    def testBesProtectAdcpmNotfiltered(self):
        """
        test bes_proctect_ad_cpm not filtered.
        """
        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                             '{"key":"refresh_count","value":"5"},' \
                             '{"key":"min_cpm", "value":"0"},' \
                             '{"key":"fenrun_1288","value_list":[' \
                             '{"key":"wi","value":"1288_wi"},' \
                             '{"key":"fn","value":"1288_fn"},' \
                             '{"key":"ctk","value":"1288_ctk"},' \
                             '{"key":"tu","value":"1288_tu"},' \
                             '{"key":"adclass","value":"1288_adclass"},' \
                             '{"key":"tm","value":"1288_tm"},' \
                             '{"key":"acid","value":"1288_acid"},' \
                             '{"key":"sdk_v","value":"1288_sdkv"},' \
                             '{"key":"ssp","value":"1288_ssp"},' \
                             '{"key":"td","value":"1288_td"},' \
                             '{"key":"ch","value":"1288_ch"},' \
                             '{"key":"nttp","value":"1288_nttp"},' \
                             '{"key":"app_sid","value":"1288_appsid"}]}]}'
        confdict = {"src_num": 1,
                    "src_id_0": 1288,
                    "req_num_0": 3,
                    "passport": 987654321,
                    "refer": "https://xianzhao.refer",
                    "baidu_id": "9EE5CDEAA29D10B31F940C434A447B9D",
                    "general_trans_data": general_trans_data,
                    "req_print": "wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                                 "wnettype:2;ua:hewu_ua_11;" \
                                 "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                                 "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "bes_proctect_ad_cpm: switch on"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes_proctect_ad_cpm: adv ad_cpm[5]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes_proctect_ad_cpm: not filtered, ad_cpm[5] is greater than ad_min_cpm[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
    def testBesProtectAdcpmFiltered(self):
        """
        test bes_proctect_ad_cpm filtered.
        """
        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                             '{"key":"refresh_count","value":"5"},' \
                             '{"key":"min_cpm", "value":"6"},' \
                             '{"key":"fenrun_1288","value_list":[' \
                             '{"key":"wi","value":"1288_wi"},' \
                             '{"key":"fn","value":"1288_fn"},' \
                             '{"key":"ctk","value":"1288_ctk"},' \
                             '{"key":"tu","value":"1288_tu"},' \
                             '{"key":"adclass","value":"1288_adclass"},' \
                             '{"key":"tm","value":"1288_tm"},' \
                             '{"key":"acid","value":"1288_acid"},' \
                             '{"key":"sdk_v","value":"1288_sdkv"},' \
                             '{"key":"ssp","value":"1288_ssp"},' \
                             '{"key":"td","value":"1288_td"},' \
                             '{"key":"ch","value":"1288_ch"},' \
                             '{"key":"nttp","value":"1288_nttp"},' \
                             '{"key":"app_sid","value":"1288_appsid"}]}]}'
        confdict = {"src_num": 1,
                    "src_id_0": 1288,
                    "req_num_0": 3,
                    "passport": 987654321,
                    "refer": "https://xianzhao.refer",
                    "baidu_id": "9EE5CDEAA29D10B31F940C434A447B9D",
                    "general_trans_data": general_trans_data,
                    "req_print": "wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                                 "wnettype:2;ua:hewu_ua_11;" \
                                 "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                                 "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "bes_proctect_ad_cpm: switch on"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes_proctect_ad_cpm: adv ad_cpm[5]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes_proctect_ad_cpm: filtered, ad_cpm[5] is less than ad_min_cpm[6000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "delete adv[1], reason[127]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testBesTuUserRoiqAdcpm(self):
        """
        test_bes_tu_user_roiq_adcpm
        """
        # switches
        confdict = {"DYNC_enable_adjust_tu_user_roiq_adcpm": "1"}
        self.t.feedas.setConfsValue("switches", **confdict)

        # proxy stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"idea_id":111111111, "unit_id":111111111,
                    "plan_id":111111111, "user_id":111111111, "bid":4000,
                    "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, "trans_type":4,
                    "brand": "brand112"}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        # dict
        bes_tu_user_roiq_adcpm_dict = BesTuUserRoiqAdcpmDict()
        bes_tu_user_roiq_adcpm_dict.append(**{"cmatch": 700, "app_sid": "1288_appsid", "tu": "1288_tu",
                                                "adv_id": 111111111, "trans_type": 4,
                                                "roiq_adcpm_info": "[\t0\t1000000\t2.0\t1\t0\t]"})
        self.t.feedas.setReloadFile(BesTuUserRoiqAdcpmDict, bes_tu_user_roiq_adcpm_dict)

        # req
        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                             '{"key":"refresh_count","value":"5"},' \
                             '{"key":"min_cpm", "value":"6"},' \
                             '{"key":"fenrun_1288","value_list":[' \
                             '{"key":"wi","value":"1288_wi"},' \
                             '{"key":"fn","value":"1288_fn"},' \
                             '{"key":"ctk","value":"1288_ctk"},' \
                             '{"key":"tu","value":"1288_tu"},' \
                             '{"key":"adclass","value":"1288_adclass"},' \
                             '{"key":"tm","value":"1288_tm"},' \
                             '{"key":"acid","value":"1288_acid"},' \
                             '{"key":"sdk_v","value":"1288_sdkv"},' \
                             '{"key":"ssp","value":"1288_ssp"},' \
                             '{"key":"td","value":"1288_td"},' \
                             '{"key":"ch","value":"1288_ch"},' \
                             '{"key":"nttp","value":"1288_nttp"},' \
                             '{"key":"app_sid","value":"1288_appsid"}]}]}'
        confdict = {"src_num": 1,
                    "src_id_0": 1288,
                    "req_num_0": 3,
                    "passport": 987654321,
                    "refer": "https://xianzhao.refer",
                    "baidu_id": "9EE5CDEAA29D10B31F940C434A447B9D",
                    "general_trans_data": general_trans_data,
                    "req_print": "wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                                 "wnettype:2;ua:hewu_ua_11;" \
                                 "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                                 "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.restart()
        self.t.tester.sendReq()

    def testBundleIdUsePlaintext(self):
        """
        test bundle id use plaintext
        """
        confdict = {"DYNC_bundle_id_use_plaintext": "1",
                    "DYNC_url_wildcard_add_bundle_id": "1",
                    "DYNC_add_adx_trans": "1"}
        self.t.feedas.setConfsValue("switches", **confdict)
        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                             '{"key":"refresh_count","value":"5"},' \
                             '{"key":"min_cpm", "value":"0"},' \
                             '{"key":"fenrun_1288","value_list":[' \
                             '{"key":"wi","value":"1288_wi"},' \
                             '{"key":"fn","value":"1288_fn"},' \
                             '{"key":"ctk","value":"1288_ctk"},' \
                             '{"key":"tu","value":"1288_tu"},' \
                             '{"key":"adclass","value":"1288_adclass"},' \
                             '{"key":"tm","value":"1288_tm"},' \
                             '{"key":"acid","value":"1288_acid"},' \
                             '{"key":"sdk_v","value":"1288_sdkv"},' \
                             '{"key":"ssp","value":"1288_ssp"},' \
                             '{"key":"td","value":"1288_td"},' \
                             '{"key":"ch","value":"1288_ch"},' \
                             '{"key":"nttp","value":"1288_nttp"},' \
                             '{"key":"app_sid","value":"1288_appsid"}]}]}'
        confdict = {"src_num": 1,
                    "src_id_0": 1288,
                    "req_num_0": 3,
                    "passport": 987654321,
                    "refer": "https://xianzhao.refer",
                    "baidu_id": "9EE5CDEAA29D10B31F940C434A447B9D",
                    "adx_req_trans":"{\"id\":\"123\", \"mobile\":{\"app_identifier\":\"com.baidu.mobads.demo.main\"}}",
                    "general_trans_data": general_trans_data,
                    "req_print": "wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                                 "wnettype:2;ua:hewu_ua_11;" \
                                 "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                                 "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        bundle_id_appsid_black_dict = BundleIdAppsidBlackDict()
        bundle_id_appsid_black_dict.append(**{"app_sid": "1288_appsid"})
        self.t.feedas.setReloadFile(BundleIdAppsidBlackDict, bundle_id_appsid_black_dict)
        self.t.feedas.restart()
        self.t.tester.sendReq()
        
        exp_str = "app_sid[1288_appsid] in black dict not use plaintext[25a9abfdd28cc667d1bdc549e9ef9fbb]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
    
