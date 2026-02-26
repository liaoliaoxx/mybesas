#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: miaohaiwei
@copyright: Baidu Inc
@date: 2019.09.03
"""
from lib.feedasmodule.feedas_import import *
import time

class TestBesTuBasedMinbidCase(FeedAsCase):
    """
    bes tu based minbid 
    """

    OWNER = "miaohaiwei"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """公用配置等可在这里写"""


        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 43)
        self.t.feedas.ModifyConfByCfmod("src_info",
                "src_infos[src_id=1301].product_type",
                "5")
        self.t.feedas.ModifyConfByCfmod("src_info",
                "src_infos[src_id=1301].gid",
                "43")

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare]."\
                "plugin_desc[plugin_name=set_status].alive", 1)
        
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare]."\
                "plugin_desc[plugin_name=set_status]."\
                "plugin_params.is_set_minbid", 1)
        
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare]."\
                "plugin_desc[plugin_name=set_status]."\
                "plugin_params.minbid", 345)
        
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare]."\
                "plugin_desc[plugin_name=set_status]."\
                "plugin_params.is_set_tu_based_minbid", 1)

        confdict = {
            "DYNC_notice_add_tu_appsid_fix": "1"
            }
        self.t.feedas.setConfsValue("switches", **confdict)

        tu_based_minbid_dict = BesTuBasedMinbidDict()
        tu_based_minbid_dict.append(**{"src_id":1301, "app_sid":"app", "tu":"*", "trans_type":"1",\
                "tu_based_minbid":5})
        tu_based_minbid_dict.append(**{"src_id":1301, "app_sid":"app", "tu":"*", "trans_type":"*",\
                "tu_based_minbid":10})
        tu_based_minbid_dict.append(**{"src_id":1301, "app_sid":"app", "tu":"1301_tu", "trans_type":"*",\
                "tu_based_minbid":20})
        tu_based_minbid_dict.append(**{"src_id":1301, "app_sid":"app", "tu":"1301_tu", "trans_type":"1",\
                "tu_based_minbid":30})
        self.t.feedas.setReloadFile(BesTuBasedMinbidDict, tu_based_minbid_dict)

    def testTransTypeSize(self):
        """
        testTransTypeSize
        """
        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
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
            "src_id_0":1301,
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
        
        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()

        update = [
                {"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 1, "idea_id": 1,\
                "bid": 300, "trans_type": 1},\

                {"user_id": 2, "plan_id": 2, "unit_id": 2, "winfo_id": 2, "idea_id": 2,\
                "bid": 300, "trans_type": 2},\
                ]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "adv[1] before tu_based_minbid minbid[345]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "adv[2] before tu_based_minbid minbid[345]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "seek src_id[1301] tu[1301_tu] app_sid[app] trans_type[1] for minbid[30]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "seek src_id[1301] tu[1301_tu] app_sid[app]  for minbid[20]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "adv[1] after tu_based_minbid minbid[30]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "adv[2] after tu_based_minbid minbid[20]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def testTransAppSidSize(self):
        """
        testTransAppSidSize 
        """
        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"refresh_count","value":"5"},' \
                '{"key":"app_sid", "value":"app"},' \
                '{"key":"tu", "value":"other_tu"}, {"key": "fenrun_1301", "value_list":[' \
                    '{"key":"wi","value":"1301_wi"},' \
                    '{"key":"fn","value":"1301_fn"},' \
                    '{"key":"ctk","value":"1301_ctk"},' \
                    '{"key":"tu","value":"other_tu"},' \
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
            "src_id_0":1301,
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
        
        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()

        update = [
                {"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 1, "idea_id": 1,\
                "bid": 300, "trans_type": 1},\

                {"user_id": 2, "plan_id": 2, "unit_id": 2, "winfo_id": 2, "idea_id": 2,\
                "bid": 300, "trans_type": 2},\
                ]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "adv[1] before tu_based_minbid minbid[345]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "adv[2] before tu_based_minbid minbid[345]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "seek src_id[1301] app_sid[app] trans_type[1] for minbid[5]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "seek src_id[1301] app_sid[app] for minbid[10]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "adv[1] after tu_based_minbid minbid[5]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "adv[2] after tu_based_minbid minbid[10]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
