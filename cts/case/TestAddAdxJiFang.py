#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: xuxueyi
@copyright: Baidu Inc
@date: 2019.9.6
"""
from lib.feedasmodule.feedas_import import *
import time

class TestAdxJiFanfang(FeedAsCase):
    """
     adx_jifang case
    """
    OWNER = "xuxueyi"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = ["testAddAdxJiFanfangNormal"] # TODO: need fix

    def setUp(self):
		"""add adx_jifang"""
		update = [{"idea_id": 520, "winfo_id": 13, "user_id": 14, "pic_csid": ["1111,1111", "2222,2222"]}]
		feedbsdata = FeedAsFeedProxyStubData()
		feedbsdata.setAd(len(update), update)
		self.t.feedproxystub.setFPData(feedbsdata)
		feedproxydata = FeedAsFeedProxyStubData()
		feedproxydata.setAd(len(update), update)
		self.t.feedproxystub.setFPData(feedproxydata)

    def testAddAdxJiFanfangNormal(self):
		"""add adx_jifang"""
		confdict = {
                "DYNC_adx_jifang_on": 1,
				"DYNC_component_mt": 1,
                }
		self.t.feedas.setConfsValue("switches", **confdict)
		general_trans_data = '{"data_type":"feedas",' \
						'"trans_info_list":[{"key":"mr","value":"1" },'\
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
		exp_str = "adx_jifang[1]"
		AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
		exp_str = "adv[520] add adx_jifang[1]"
		AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testAddAdxJiFanfangNullValue(self):
		"""add adx_jifang"""
		confdict = {
                "DYNC_adx_jifang_on": 1,
				"DYNC_component_mt": 1,
                }
		self.t.feedas.setConfsValue("switches", **confdict)
		general_trans_data = '{"data_type":"feedas",' \
						'"trans_info_list":[{"key":"mr","value":"" },\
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
		exp_str = "adx_jifang[1]"
		AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
		exp_str = "adv[520] add adx_jifang[1]"
		AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
    def testAddAdxJiFanfangNullKey(self):
		"""add adx_jifang"""
		confdict = {
                "DYNC_adx_jifang_on": 1,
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
		exp_str = "adx_jifang[1]"
		AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
		exp_str = "adv[520] add adx_jifang[1]"
		AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))

