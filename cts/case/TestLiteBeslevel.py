#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: keshuai
@copyright: Baidu Inc
@date: 2021-09-02
"""
from lib.feedasmodule.feedas_import import *

class TestLiteBeslevel(FeedAsCase):
    """
    adjust beslevel by upstream lite_bes_level
    """
    OWNER = "keshuai"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """common config"""
        confdict = {
                "src_num":1,
                "src_id_0":1251,
                "req_num_0":2,
                "passport":987654321,
                "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
                "general_trans_data":"",
                "bes_level":6,
                "lite_bes_level":98,
                "shown_info":"",
                "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                        wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                        cuid:A377367517B4C7570DE8A5B1EB191DD2"
                        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)


    def test_lite_bes_level(self):
        """ test lite bes level"""
        switches = {
                "DYNC_lite_bes_level": "1",
                "DYNC_add_adx_trans": "1"}
        self.t.feedas.setConfsValue("switches", **switches)
        self.t.feedas.ModifyConfByCfmod("global_params", "lite_bes_level_upstream", "98,99")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_level_frame_srcids", "1251")

        confdict = {  
            "src_num":1,
            "src_id_0":1251,
            "req_num_0":1,
            "passport":987654321,
            "adx_req_trans": "{\"id\":\"123\",\"antitag\":{\"level\":400} }"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_log = "bes_level changed by lite_bes_level[98]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))

    def test_parse_router_tag(self):
        """ test router tag"""
        switches = {
                "DYNC_enable_bes_level_hack": "1",
                "DYNC_add_adx_trans": "1"}
        self.t.feedas.setConfsValue("switches", **switches)

        confdict = {  
            "src_num":1,
            "src_id_0":1251,
            "req_num_0":1,
            "passport":987654321,
            "bes_level":5,
            "ROUTER_TAG":"esaproxy_dz",
            "adx_req_trans": "{\"id\":\"123\",\"antitag\":{\"level\":400} }"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_log = "parse router_tag[esaproxy_dz]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))
        exp_log = "fix router_tag[esaproxy_dz] bes_level[6]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))

    def test_parse_router_tag_update(self):
        """ test router tag update"""
        switches = {
                "DYNC_enable_bes_level_hack": "1",
                "DYNC_add_adx_trans": "1",
                "DYNC_enable_adjust_bes_level_hack": "1"}
        self.t.feedas.setConfsValue("switches", **switches)

        confdict = {  
            "src_num":1,
            "src_id_0":1251,
            "req_num_0":1,
            "passport":987654321,
            "bes_level":5,
            "ROUTER_TAG":"esaproxy_dz",
            "adx_req_trans": "{\"id\":\"123\",\"antitag\":{\"level\":400} }"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_log = "parse router_tag[esaproxy_dz]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))
        exp_log = "fix router_tag[esaproxy_dz] bes_level[5]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))

    def test_dpa_trans(self):
        """ test dsp trans"""
        switches = {
                "DYNC_trans_activity_bes_level": "1",
                "DYNC_add_iad_ex": "1",
                "DYNC_add_iad_ex_asp": "1",
                "DYNC_fix_iad_ex": "1",
                "DYNC_add_getui_iad_ex": "1",
                "DYNC_bes_remark_iad_ex": "1",
                "DYNC_iad_ex_to_als_log": "1",
                "DYNC_bes_remark_iad_ex_v2": "1",
                "DYNC_iad_ex_to_als_log_new": "1",
                "DYNC_notice_add_tu_appsid_fix": "1",
                "DYNC_notice_add_tu_appsid_fix": "1",
                "DYNC_user_search_info": "1",
                "DYNC_add_adx_trans": "1"}

        self.t.feedas.setConfsValue("switches", **switches)

        general_trans_data = '{"data_type":"feedas",'\
            '"trans_info_list": [{"key":"iadex","value":"1035"},' \
                '{"key":"refresh_count","value":"5"},' \
                '{"key":"app_sid", "value":"app"},' \
                '{"key":"tu", "value":"713_tu"}, {"key": "fenrun_1301", "value_list":[' \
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
                    '{"key":"app_sid","value":"app"}]}]}'
        confdict = {  
            "src_num":1,
            "src_id_0":1251,
            "req_num_0":1,
            "passport":987654321,
            "bes_level":98,
            "general_trans_data": general_trans_data,
            "req_print": "req_print:wadptid:8888;wuid:wiaui_1309841333_7833;wosid:2;wbwsver;\
                IE_explorer;wosver:windows;wbwsid:800;wpt:2;wnettype:1;cuid:A377367517B4C7570DE8A5B1EB191DD2;",
            "adx_req_trans": "{\"id\":\"123\",\"antitag\":{\"level\":400} }"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        trans_act_bes_level_blacklist = TransActBesLevelBlacklist()
        trans_act_bes_level_blacklist.append(**{"app_sid": "abc"})
        self.t.feedas.setReloadFile(TransActBesLevelBlacklist, trans_act_bes_level_blacklist)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "get applist[1] for activity"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "trans bes_level[6] for activity"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_dpa_trans_with_blacklist(self):
        """ test dsp trans blacklist"""
        switches = {
                "DYNC_trans_activity_bes_level": "1",
                "DYNC_add_iad_ex": "1",
                "DYNC_add_iad_ex_asp": "1",
                "DYNC_fix_iad_ex": "1",
                "DYNC_add_getui_iad_ex": "1",
                "DYNC_bes_remark_iad_ex": "1",
                "DYNC_iad_ex_to_als_log": "1",
                "DYNC_bes_remark_iad_ex_v2": "1",
                "DYNC_iad_ex_to_als_log_new": "1",
                "DYNC_notice_add_tu_appsid_fix": "1",
                "DYNC_notice_add_tu_appsid_fix": "1",
                "DYNC_user_search_info": "1",
                "DYNC_add_adx_trans": "1"}
        self.t.feedas.setConfsValue("switches", **switches)

        general_trans_data = '{"data_type":"feedas",'\
            '"trans_info_list": [{"key":"iadex","value":"1035"},' \
                '{"key":"refresh_count","value":"5"},' \
                '{"key":"app_sid", "value":"app"},' \
                '{"key":"tu", "value":"713_tu"}, {"key": "fenrun_1301", "value_list":[' \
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
                    '{"key":"app_sid","value":"app"}]}]}'

        confdict = {  
            "src_num":1,
            "src_id_0":1251,
            "req_num_0":1,
            "passport":987654321,
            "bes_level":98,
            "general_trans_data": general_trans_data,
            "req_print": "req_print:wadptid:8888;wuid:wiaui_1309841333_7833;wosid:2;wbwsver;\
                IE_explorer;wosver:windows;wbwsid:800;wpt:2;wnettype:1;cuid:A377367517B4C7570DE8A5B1EB191DD2;",
            "adx_req_trans": "{\"id\":\"123\",\"antitag\":{\"level\":400} }"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        trans_act_bes_level_blacklist = TransActBesLevelBlacklist()
        trans_act_bes_level_blacklist.append(**{"app_sid": "app"})
        self.t.feedas.setReloadFile(TransActBesLevelBlacklist, trans_act_bes_level_blacklist)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "get applist[1] for activity"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "app_sid[app] hit blacklist"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_dpa_trans_adjust(self):
        """ test dsp trans"""
        switches = {
                "DYNC_trans_activity_bes_level": "1",
                "DYNC_add_iad_ex": "1",
                "DYNC_add_iad_ex_asp": "1",
                "DYNC_fix_iad_ex": "1",
                "DYNC_add_getui_iad_ex": "1",
                "DYNC_bes_remark_iad_ex": "1",
                "DYNC_iad_ex_to_als_log": "1",
                "DYNC_bes_remark_iad_ex_v2": "1",
                "DYNC_iad_ex_to_als_log_new": "1",
                "DYNC_notice_add_tu_appsid_fix": "1",
                "DYNC_notice_add_tu_appsid_fix": "1",
                "DYNC_user_search_info": "1",
                "DYNC_add_adx_trans": "1",
                "DYNC_enable_adjust_bes_level_hack": "1"}

        self.t.feedas.setConfsValue("switches", **switches)

        general_trans_data = '{"data_type":"feedas",'\
            '"trans_info_list": [{"key":"iadex","value":"1035"},' \
                '{"key":"refresh_count","value":"5"},' \
                '{"key":"app_sid", "value":"app"},' \
                '{"key":"tu", "value":"713_tu"}, {"key": "fenrun_1301", "value_list":[' \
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
                    '{"key":"app_sid","value":"app"}]}]}'
        confdict = {  
            "src_num":1,
            "src_id_0":1251,
            "req_num_0":1,
            "passport":987654321,
            "bes_level":98,
            "general_trans_data": general_trans_data,
            "req_print": "req_print:wadptid:8888;wuid:wiaui_1309841333_7833;wosid:2;wbwsver;\
                IE_explorer;wosver:windows;wbwsid:800;wpt:2;wnettype:1;cuid:A377367517B4C7570DE8A5B1EB191DD2;",
            "adx_req_trans": "{\"id\":\"123\",\"antitag\":{\"level\":400} }"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        trans_act_bes_level_blacklist = TransActBesLevelBlacklist()
        trans_act_bes_level_blacklist.append(**{"app_sid": "abc"})
        self.t.feedas.setReloadFile(TransActBesLevelBlacklist, trans_act_bes_level_blacklist)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "get applist[1] for activity"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "trans bes_level[5] for activity"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_dianshang_dpa(self):
        """ test test_dianshang_dpa"""
        switches = {
                "DYNC_jingdong_dpa_switch": "1",
                "DYNC_add_iad_ex": "1",
                "DYNC_add_iad_ex_asp": "1",
                "DYNC_fix_iad_ex": "1",
                "DYNC_add_getui_iad_ex": "1",
                "DYNC_bes_remark_iad_ex": "1",
                "DYNC_iad_ex_to_als_log": "1",
                "DYNC_bes_remark_iad_ex_v2": "1",
                "DYNC_iad_ex_to_als_log_new": "1",
                "DYNC_notice_add_tu_appsid_fix": "1",
                "DYNC_notice_add_tu_appsid_fix": "1",
                "DYNC_user_search_info": "1",
                "DYNC_add_adx_trans": "1",
                "DYNC_enable_adjust_bes_level_hack": "1"}

        self.t.feedas.setConfsValue("switches", **switches)

        general_trans_data = '{"data_type":"feedas",'\
            '"trans_info_list": [{"key":"iadex","value":"1035"},' \
                '{"key":"refresh_count","value":"5"},' \
                '{"key":"app_sid", "value":"app"},' \
                '{"key":"tu", "value":"713_tu"}, {"key": "fenrun_1301", "value_list":[' \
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
                    '{"key":"app_sid","value":"app"}]}]}'
        confdict = {  
            "src_num":1,
            "src_id_0":1251,
            "req_num_0":1,
            "passport":987654321,
            "bes_level":97,
            "general_trans_data": general_trans_data,
            "req_print": "req_print:wadptid:8888;wuid:wiaui_1309841333_7833;wosid:2;wbwsver;\
                IE_explorer;wosver:windows;wbwsid:800;wpt:2;wnettype:1;cuid:A377367517B4C7570DE8A5B1EB191DD2;",
            "adx_req_trans": "{\"id\":\"123\",\"antitag\":{\"level\":400} }"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        trans_act_bes_level_blacklist = TransActBesLevelBlacklist()
        trans_act_bes_level_blacklist.append(**{"app_sid": "abc"})
        self.t.feedas.setReloadFile(TransActBesLevelBlacklist, trans_act_bes_level_blacklist)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "begin stra desc[5]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "appbit[1] appbit_index[0] bit_idx[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "is_dianshang_dpa_suc[1] for jingdong_dpa"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "set ignore_proxy_module[0], kaiwu_client_id[9]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
