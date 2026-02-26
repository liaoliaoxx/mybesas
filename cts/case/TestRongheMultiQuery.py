#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: wangkezhong
@copyright: Baidu Inc
@date: 2019.03.06
"""
from lib.feedasmodule.feedas_import import *
import time

class TestRongheMultiQuery(FeedAsCase):
    """
    TestRongheMultiQuery
    """

    OWNER = "wangkezhong"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = ['testRongheWithMultiQuery', 'testRongheWithMultiQueryAddOriQuerys', 'testRongheWithMultiQueryLimit',
        'testRongheWithMultiQueryToGBK', 'testRongheWithNULLMultiQuery', 'testRongheWithoutMultiQuery']

    def setUp(self):
        """公用配置等可在这里写"""

        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"refresh_count","value":"5"}, {"key":"app_sid", "value":"test_appsid"},' \
                '{"key":"rh_mul_qry","value_list":[ '\
                    '{"key":"0","value":"xianhua1"},' \
                    '{"key":"1","value":"xianhua2"},' \
                    '{"key":"2","value":"xianhua3"}]}]}'
        
        confdict = {
            "src_num":1,
            "src_id_0":1416,
            "req_num_0":2,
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
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 73)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "src_id_conf[1].src_id", 1416)


        confdict = { "DYNC_ronghe_multi_query":"1"}

        self.t.feedas.setConfsValue("switches", **confdict)
        

    def testRongheWithMultiQuery(self):
        """testRongheWithMultiQuery"""

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "aspreq get ronghe_multi_query_list is query:[xianhua1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "aspreq get ronghe_multi_query_list is query:[xianhua2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "aspreq get ronghe_multi_query_list is query:[xianhua3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # exp_str = "ronghe mid page huichuan_multi_query add query[xianhua1]"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        # exp_str = "ronghe mid page huichuan_multi_query add query[xianhua2]"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        # exp_str = "ronghe mid page huichuan_multi_query add query[xianhua3]"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


        exp_str = "ronghe_multi_query in asp log is [xianhua1|xianhua2|xianhua3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

   
    def testRongheWithoutMultiQuery(self):
        """testRongheWithoutMultiQuery """

        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"refresh_count","value":"5"}, {"key":"app_sid", "value":"test_appsid"}]}'

        confdict = {
            "src_num":1,
            "src_id_0":1416,
            "req_num_0":2,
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

        exp_str = "aspreq get ronghe_multi_query_list is query:[xianhua1]"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "aspreq get ronghe_multi_query_list is query:[xianhua2]"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "aspreq get ronghe_multi_query_list is query:[xianhua3]"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
        
        # exp_str = "ronghe mid page huichuan_multi_query add query[xianhua1]"
        # AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
        # exp_str = "ronghe mid page huichuan_multi_query add query[xianhua2]"
        # AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
        # exp_str = "ronghe mid page huichuan_multi_query add query[xianhua3]"
        # AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))


        exp_str = "ronghe_multi_query in asp log is [xianhua1|xianhua2|xianhua3]"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))

    def testRongheWithNULLMultiQuery(self):
        """testRongheWithoutMultiQuery """

        
        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"refresh_count","value":"5"}, {"key":"app_sid", "value":"test_appsid"},' \
                '{"key":"rh_mul_qry","value_list":[]}]}'

        confdict = {
            "src_num":1,
            "src_id_0":1416,
            "req_num_0":2,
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

        exp_str = "aspreq get ronghe_multi_query_list is query:[xianhua1]"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "aspreq get ronghe_multi_query_list is query:[xianhua2]"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "aspreq get ronghe_multi_query_list is query:[xianhua3]"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
        
        # exp_str = "ronghe mid page huichuan_multi_query add query[xianhua1]"
        # AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
        # exp_str = "ronghe mid page huichuan_multi_query add query[xianhua2]"
        # AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
        # exp_str = "ronghe mid page huichuan_multi_query add query[xianhua3]"
        # AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))


        exp_str = "ronghe_multi_query in asp log is [xianhua1|xianhua2|xianhua3]"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
        
    def testRongheWithMultiQueryAddOriQuerys(self):
        """testRongheWithMultiQueryAddOriQuerys"""

        confdict = {"DYNC_enable_ronghe_multi_query_list":"1",
                    "DYNC_user_search_info": "1"}

        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "ori_query add ronghe_multi_query_list[xianhua1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ori_query add ronghe_multi_query_list[xianhua2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ori_query add ronghe_multi_query_list[xianhua3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ori_query add ronghe_multi_query_list."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testRongheWithMultiQueryToGBK(self):
        """testRongheWithMultiQueryToGBK"""

        query1 = "鲜花"
        query1 = query1.decode('gbk').encode('utf-8')
        query2 = "菊花"
        query2 = query2.decode('gbk').encode('utf-8')
        query3 = "玫瑰"
        query3 = query3.decode('gbk').encode('utf-8')

        general_trans_data = ('{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"refresh_count","value":"5"}, {"key":"app_sid", "value":"test_appsid"},' \
                '{"key":"rh_mul_qry","value_list":[ '\
                    '{"key":"0","value":"%s"},' \
                    '{"key":"1","value":"%s"},' \
                    '{"key":"2","value":"%s"}]}]}') % (query1, query2, query3)
        
        confdict = {
            "src_num":1,
            "src_id_0":1416,
            "req_num_0":2,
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
        
        confdict = {"DYNC_enable_ronghe_multi_query_list_togbk":"1",
                    "DYNC_user_search_info": "1",
                    "DYNC_enable_ronghe_multi_query_list":"1"}

        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "aspreq get ronghe_multi_query_list_to_gbk is query:[鲜花]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "aspreq get ronghe_multi_query_list_to_gbk is query:[菊花]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "aspreq get ronghe_multi_query_list_to_gbk is query:[玫瑰]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ori_query add ronghe_multi_query_list[鲜花]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ori_query add ronghe_multi_query_list[菊花]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ori_query add ronghe_multi_query_list[玫瑰]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testRongheWithMultiQueryLimit(self):
        """testRongheWithMultiQueryLimit"""

        confdict = {"DYNC_enable_ronghe_multi_query_list_limit":"1",
                    "DYNC_user_search_info": "1",
                    "DYNC_enable_ronghe_multi_query_list":"1"}

        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "ronghe_multi_query_list_limit[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ori_query add ronghe_multi_query_list[xianhua1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
