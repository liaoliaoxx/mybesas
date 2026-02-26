#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: xuxueyi
@copyright: Baidu Inc
@date: 2019.7.25
"""
from lib.feedasmodule.feedas_import import *
import time

class TestBeid(FeedAsCase):
    """
     beid case
    """
    OWNER = "xuxueyi"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = ["testAddBeidNormal", "testFloadBlueWord", "testUnidRcvI_1", "testUnidRcvI_max"] # TODO: need fix

    def setUp(self):
        """add beid"""
        update = [{"idea_id": 520, "winfo_id": 13, "user_id": 14, "pic_csid": ["1111,1111", "2222,2222"]}]
        feedbsdata = FeedAsFeedProxyStubData()
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        feedproxydata = FeedAsFeedProxyStubData()
        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)

    def testAddBeidNormal(self):
        """add beid"""
        confdict = {
                "DYNC_beid_on": 1,
                "DYNC_simns_nl_tag": 1,
                "DYNC_component_mt": 1,
                "DYNC_compatible_wildcard": 1,
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        general_trans_data = '{"data_type":"feedas",' \
                        '"trans_info_list":[{"key":"beid","value":"111111" },'\
                             '{"key":"location_type","value":"0" },'\
                             '{"key":"fc_mt_whitelist_new","value_list":['\
                                                   '{"key":"mt_id_1", "value":"3177"},' \
                                                   '{"key":"mt_id_2", "value":"3177"}]}]}'
        confdict = {
            "src_num":1,
            "src_id_0":1250,
            "req_num_0":4,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "shown_info":"",
            "req_print":"wadptid:555555511118888; wuid:wiaui_1309841333_7833; \
                    wosid:1; wbwsver:IE_explorer; wosver:windows; \
                    wbwsid:800; wpt:2; cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.restart()
        self.t.tester.sendReq('')
        exp_str = "beid[111111]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[520] add beid[111111]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "add compatible_wildcard"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "add compatible wildcard"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "set simns funnel src:1250"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "location_type[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testFloadBlueWord(self):
        """add beid"""
        confdict = {
                "DYNC_beid_on": 1,
                "DYNC_simns_nl_tag": 1,
                "DYNC_component_mt": 1,
                "DYNC_add_float_blue_word": 1,
                "DYNC_compatible_wildcard": 1,
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        general_trans_data = '{"data_type":"feedas",' \
                        '"trans_info_list":[{"key":"beid","value":"111111" },'\
                             '{"key":"fc_mt_whitelist_new","value_list":['\
                                                   '{"key":"mt_id_1", "value":"3177"},' \
                                                   '{"key":"mt_id_2", "value":"3177"}]},' \
                                                   '{"key":"fbwl","value_list":['\
                                                   '{"key":"mt_id_1", "value":"word1"},' \
                                                   '{"key":"mt_id_2", "value":"word2"}]}]}'
        confdict = {
            "src_num":1,
            "src_id_0":1250,
            "req_num_0":4,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "shown_info":"",
            "req_print":"wadptid:555555511118888; wuid:wiaui_1309841333_7833; \
                    wosid:1; wbwsver:IE_explorer; wosver:windows; \
                    wbwsid:800; wpt:2; cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.restart()
        self.t.tester.sendReq('')
        exp_str = "beid[111111]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[520] add beid[111111]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "add compatible_wildcard"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "add compatible wildcard"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "aspreq get real component word :[word1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "aspreq get real component word :[word2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "add genneral blue word:word1"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "add genneral blue word:word2"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "set simns funnel src:1250"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testQueryTradeList(self):
        """add beid"""
        confdict = {
                "DYNC_beid_on": 1,
                "DYNC_component_mt": 1,
                "DYNC_query_trade_list": 1,
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        general_trans_data = '{"data_type":"feedas",' \
                        '"trans_info_list":[{"key":"beid","value":"111111" },'\
                             '{"key":"fc_mt_whitelist_new","value_list":['\
                                                   '{"key":"mt_id_1", "value":"3177"},' \
                                                   '{"key":"mt_id_2", "value":"3177"}]},'\
                             '{"key":"query_trade_list","value_list":['\
                                                   '{"key":"0", "value":"234"},' \
                                                   '{"key":"1", "value":"256"}]}]}'
        confdict = {
            "src_num":1,
            "src_id_0":1250,
            "req_num_0":4,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "shown_info":"",
            "req_print":"wadptid:555555511118888; wuid:wiaui_1309841333_7833; \
                    wosid:1; wbwsver:IE_explorer; wosver:windows; \
                    wbwsid:800; wpt:2; cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.restart()
        self.t.tester.sendReq('')
        exp_str = "aspreq get real query trade_id id:[234]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "aspreq get real query trade_id id:[256]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "feedproxy query_trade_list trade id:[234]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "feedproxy query_trade_list trade id:[256]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testAddSensitivePackage(self):
        """add sensitive package"""
        confdict = {
                "DYNC_add_sensitive_package": 1,
                "DYNC_component_mt": 1,
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        general_trans_data = '{"data_type":"feedas",' \
                        '"trans_info_list":[{"key":"sensitive_flag_words","value":"wo,ai,ni" },'\
                             '{"key":"fc_mt_whitelist_new","value_list":['\
                                                   '{"key":"mt_id_1", "value":"3177"},' \
                                                   '{"key":"mt_id_2", "value":"3177"}]}]}'
        confdict = {
            "src_num":1,
            "src_id_0":1250,
            "req_num_0":4,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "shown_info":"",
            "req_print":"wadptid:555555511118888; wuid:wiaui_1309841333_7833; \
                    wosid:1; wbwsver:IE_explorer; wosver:windows; \
                    wbwsid:800; wpt:2; cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.restart()
        self.t.tester.sendReq('')
        exp_str = "sensitive_package[wo,ai,ni]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "proxy sensitive_package is:[wo,ai,ni]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testAddGpsToStore(self):
        """add gps store"""
        confdict = {
                "DYNC_add_gps_to_store": 1,
                "DYNC_component_mt": 1,
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        general_trans_data = '{"data_type":"feedas",' \
                        '"trans_info_list":[{"key":"sensitive_flag_words","value":"wo,ai,ni" },'\
                             '{"key":"fc_mt_whitelist_new","value_list":['\
                                                   '{"key":"mt_id_1", "value":"3177"},' \
                                                   '{"key":"mt_id_2", "value":"3177"}]}]}'
        confdict = {
            "src_num":1,
            "src_id_0":1250,
            "req_num_0":4,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "shown_info":"",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;\
                    wosid:1;wbwsver:IE_explorer;wosver:windows;\
                    wbwsid:800;wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2;gps:12944520_4845495_40_131_1536574019000"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.restart()
        self.t.tester.sendReq('')
        exp_str = "feedproxy set as_general_trans_info gps[12944520_4845495_40_131_1536574019000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testAddProxyCacheType(self):
        """add cache type"""
        confdict = {
                "DYNC_add_as_proxy_cache_label":1
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        general_trans_data = '{"data_type":"feedas",' \
                        '"trans_info_list":[{"key":"sensitive_flag_words","value":"wo,ai,ni" },'\
                             '{"key":"fc_mt_whitelist_new","value_list":['\
                                                   '{"key":"mt_id_1", "value":"3177"},' \
                                                   '{"key":"mt_id_2", "value":"3177"}]}]}'
        confdict = {
            "src_num":1,
            "src_id_0":1250,
            "req_num_0":4,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "shown_info":"",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;\
                    wosid:1;wbwsver:IE_explorer;wosver:windows;\
                    wbwsid:800;wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2;gps:12944520_4845495_40_131_1536574019000"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.restart()
        self.t.tester.sendReq('')
        exp_str = "feedproxy set as_general_trans_info cache_type[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testUnidRcvI_max(self):
        """add rcv i unit """
        confdict = {
                "DYNC_beid_on": 1,
                "DYNC_component_mt": 1,
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        general_trans_data = '{"data_type":"feedas",' \
                        '"trans_info_list":[{"key":"beid","value":"111111" },'\
                             '{"key":"fc_mt_whitelist_new","value_list":['\
                                                   '{"key":"mt_id_1", "value":"3177"},' \
                                                   '{"key":"mt_id_2", "value":"3177"}]}]}'
        confdict = {
            "src_num":1,
            "src_id_0":1250,
            "req_num_0":4,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "shown_info":"",
            "req_print":"wadptid:555555511118888; wuid:wiaui_1309841333_7833; \
                    wosid:1; wbwsver:IE_explorer; wosver:windows; \
                    wbwsid:800; wpt:2; cuid:A377367517B4C7570DE8A5B1EB191DD2"}

        self.t.feedas.setConfsValue("imas_tester", **confdict)
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 1, "plan_id": 2, "unit_id": 18446744073709551615, "winfo_id": 1, "idea_id": 1, "bid": 300}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        self.t.feedas.restart()
        self.t.tester.sendReq('')
        exp_str = "rcv_url_i unit_id[18446744073709551615], plan_id[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testUnidRcvI_1(self):
        """add rcv i unit """
        confdict = {
                "DYNC_beid_on": 1,
                "DYNC_component_mt": 1,
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        general_trans_data = '{"data_type":"feedas",' \
                        '"trans_info_list":[{"key":"beid","value":"111111" },'\
                             '{"key":"fc_mt_whitelist_new","value_list":['\
                                                   '{"key":"mt_id_1", "value":"3177"},' \
                                                   '{"key":"mt_id_2", "value":"3177"}]}]}'
        confdict = {
            "src_num":1,
            "src_id_0":1250,
            "req_num_0":4,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "shown_info":"",
            "req_print":"wadptid:555555511118888; wuid:wiaui_1309841333_7833; \
                    wosid:1; wbwsver:IE_explorer; wosver:windows; \
                    wbwsid:800; wpt:2; cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.restart()
        self.t.tester.sendReq('')
        exp_str = "rcv_url_i unit_id[1], plan_id[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testAddBeidNullValue(self):
        """add beid"""
        confdict = {
                "DYNC_beid_on": 1,
                "DYNC_component_mt": 1,
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        general_trans_data = '{"data_type":"feedas",' \
                        '"trans_info_list":[{"key":"beid","value":"" },\
                             {"key":"fc_mt_whitelist_new","value_list":[' \
                                                   '{"key":"mt_id_1", "value":"3177"},' \
                                                   '{"key":"mt_id_2", "value":"3177"}]}]}'
        confdict = {
            "src_num":1,
            "src_id_0":1250,
            "req_num_0":4,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "shown_info":"",
            "req_print":"wadptid:555555511118888; wuid:wiaui_1309841333_7833; \
                    wosid:1; wbwsver:IE_explorer; wosver:windows; \
                    wbwsid:800; wpt:2; cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.restart()
        self.t.tester.sendReq('')
        exp_str = "beid[111111]"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[520] add beid[111111]"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
    def testAddBeidNullKey(self):
        """add beid"""
        confdict = {
                "DYNC_beid_on": 1,
                "DYNC_component_mt": 1,
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        general_trans_data = '{"data_type":"feedas",' \
                        '"trans_info_list":[\
                             {"key":"fc_mt_whitelist_new","value_list":[' \
                                                   '{"key":"mt_id_1", "value":"3177"},' \
                                                   '{"key":"mt_id_2", "value":"3177"}]}]}'
        confdict = {
            "src_num":1,
            "src_id_0":1250,
            "req_num_0":4,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "shown_info":"",
            "req_print":"wadptid:555555511118888; wuid:wiaui_1309841333_7833; \
                    wosid:1; wbwsver:IE_explorer; wosver:windows; \
                    wbwsid:800; wpt:2; cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.restart()
        self.t.tester.sendReq('')
        exp_str = "beid[111111]"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[520] add beid[111111]"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
    
    def testClickedAdvInfo(self):
        """clicked_adv_info"""
        confdict = {
                "DYNC_beid_on": 1,
                "DYNC_component_mt": 1,
                "DYNC_query_trade_list": 1,
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        general_trans_data = '{"data_type":"feedas",' \
                        '"trans_info_list":[{"key":"beid","value":"111111" },'\
                             '{"key":"fc_mt_whitelist_new","value_list":['\
                                                   '{"key":"mt_id_1", "value":"3177"},' \
                                                   '{"key":"mt_id_2", "value":"3177"}]},'\
                             '{"key":"source_ad_ext_info","value": "{\\"title\\":\\"clicktitle1235456\\"}"}]}'
        self.t.feedas.ModifyConfByCfmod("global_params", "clicked_adv_title_to_query_srcids", "1250") 
        confdict = {
            "src_num":1,
            "src_id_0":1250,
            "req_num_0":4,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "shown_info":"",
            "req_print":"wadptid:555555511118888; wuid:wiaui_1309841333_7833; \
                    wosid:1; wbwsver:IE_explorer; wosver:windows; \
                    wbwsid:800; wpt:2; cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.restart()
        self.t.tester.sendReq('')
        exp_str = "[parse_clicked_adv_info] aspreq get clicked_adv_title[clicktitle1235456]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[parse_clicked_adv_info] src_id[1250] set clicked_adv_title to "
        "befor_minning_original_query[clicktitle1235456]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
