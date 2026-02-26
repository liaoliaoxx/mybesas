#! /usr/bin/env python:
# -*- coding: gbk -*-

"""
@author: zhijun
@copyright: Baidu Inc
@date: 2019.06.28
"""
#from lib.feedasmodule.feedas_import import *
from lib.feedasmodule.feedas_import import FeedAsCase
from lib.feedasmodule.feedas_import import FeedAsFeedProxyStubData
from lib.feedasmodule.feedas_import import AssertTrue
from lib.feedasmodule.feedas_import import EncourageLevelDict
from lib.feedasmodule.feedas_import import BesMultiSrcBudgetDict
from lib.feedasmodule.feedas_import import BesMultiSrcChargeDict
import time

class TestOsOcpcCpcDiscount(FeedAsCase):
    """ 分OS对cpc、ocpc广告打折"""

    OWNER = "zhijun"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """公用配置等可在这里写"""
        # 本文件公用配置

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 72)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1408].product_type", "5")
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1408].gid", "72")
 
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=72].stra_desc[name=truncate].plugin_desc[plugin_name=show_control].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=72].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_status].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=72].stra_desc[name=smart_bid].plugin_desc[plugin_name=ocpc_bid].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=72].stra_desc[name=smart_bid].plugin_desc[plugin_name=user_smart_bid].alive", 1)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=72].stra_desc[name=smart_bid]."
                "plugin_desc[plugin_name=ocpc_bid].plugin_params.is_set_os_ocpc_bid_ratio", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=72].stra_desc[name=smart_bid]."
                "plugin_desc[plugin_name=ocpc_bid].plugin_params.ios_ocpc_bid_ratio", 0.95)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=72].stra_desc[name=smart_bid]."
                "plugin_desc[plugin_name=ocpc_bid].plugin_params.android_ocpc_bid_ratio", 0.9)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=72].stra_desc[name=smart_bid]."
                "plugin_desc[plugin_name=ocpc_bid].plugin_params.other_os_ocpc_bid_ratio", 0.8)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=72].stra_desc[name=smart_bid]."
                "plugin_desc[plugin_name=user_smart_bid].plugin_params.is_set_os_bid_ratio", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=72].stra_desc[name=smart_bid]."
                "plugin_desc[plugin_name=user_smart_bid].plugin_params.ios_bid_ratio", 0.96)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=72].stra_desc[name=smart_bid]."
                "plugin_desc[plugin_name=user_smart_bid].plugin_params.android_bid_ratio", 0.93)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=72].stra_desc[name=smart_bid]."
                "plugin_desc[plugin_name=user_smart_bid].plugin_params.other_os_bid_ratio", 0.83)

        confdict = {
                "DYNC_simulation_pblog": "1",
                "DYNC_component_mt": "1",
                "DYNC_tu_ignore_feedas_module": "1",
                "DYNC_feedproxy_switch": "1",
                "DYNC_flow_level_frame_v1": "1",
                "DYNC_ocpc_feedback": "1",
                "DYNC_os_ocpc_cpc_discount":"1" }
        self.t.feedas.setConfsValue("switches", **confdict)
        #set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 10000, "plan_id": 8000, "unit_id": 20000, "idea_id": 9000, "bid": 300, 
                        "bid_type": 3, "ocpc_level": 2, "ocpc_bid": 10000, "winfo_id": 2 },
                {"user_id": 10001, "plan_id": 8001, "unit_id": 20001, "idea_id": 9001, "bid": 300, 
                        "bid_type": 3, "ocpc_level": 2, "ocpc_bid": 10000, "winfo_id": 3 },
                {"user_id": 10002, "plan_id": 8002, "unit_id": 20002, "idea_id": 9002, "bid": 300, 
                        "bid_type": 1, "winfo_id": 4 },
                {"user_id": 10003, "plan_id": 8003, "unit_id": 20003, "idea_id": 9003, "bid": 300, 
                        "bid_type": 1, "winfo_id": 5 }]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        

    def test_discount_ios(self):
        """
            测试ocpc & cpc广告分os打折,ios
        """

        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                                                 '{"key":"refresh_count","value":"5"},' \
                                                 '{"key":"min_cpm", "value":"5100"},' \
                                                 '{"key":"fenrun_1408","value_list":[' \
                                                     '{"key":"tu","value":"5555555"},' \
                                                     '{"key":"app_sid","value":"1408_appsid"}]},'\
                                                 '{"key":"fc_mt_whitelist_new","value_list":[' \
                                                 '{"key":"mt_id_1", "value":"3177"},' \
                                                 '{"key":"mt_id_2", "value":"3177,16524"}]}]}'

        confdict = {
            "src_num":1,
            "src_id_0":1408,
            "req_num_0":3,
            "passport":987654321,
            "refer":"https://xianzhao.refer",
                "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                    "wnettype:2;ua:liuxianzhao_ua_11;" \
                    "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                    "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.restart()
        self.t.tester.sendReq()
        
        exp_str = "adv ideaid[9001] set ocpc_bid_ratio_iso[0.950]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "adv ideaid[9002] set bid_ratio_iso[0.960]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "adv[9003], bid_ratio[0.960000], ori_bid[300], bid[288]"
        #AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_discount_other_os(self):
        """
            测试ocpc & cpc广告分os打折,other_os
        """

        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                                                 '{"key":"refresh_count","value":"5"},' \
                                                 '{"key":"min_cpm", "value":"5100"},' \
                                                 '{"key":"fenrun_1408","value_list":[' \
                                                     '{"key":"tu","value":"5555555"},' \
                                                     '{"key":"app_sid","value":"1408_appsid"}]},'\
                                                 '{"key":"fc_mt_whitelist_new","value_list":[' \
                                                 '{"key":"mt_id_1", "value":"3177"},' \
                                                 '{"key":"mt_id_2", "value":"3177,16524"}]}]}'

        confdict = {
            "src_num":1,
            "src_id_0":1408,
            "req_num_0":3,
            "passport":987654321,
            "refer":"https://xianzhao.refer",
                "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                    "wnettype:2;ua:liuxianzhao_ua_11;" \
                    "wosid:0;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                    "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.restart()
        self.t.tester.sendReq()
        
        exp_str = "adv ideaid[9000] set ocpc_bid_ratio_other_os[0.800]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "adv ideaid[9002] set bid_ratio_other_os[0.830]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
