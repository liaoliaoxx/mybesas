#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: wangshanshan12
@copyright: Baidu Inc
@date: 2018.08.07
"""
from lib.feedasmodule.feedas_import import *
import time

class TestHuichuanGameMidpage(FeedAsCase):
    """
    huichuan game migpage with feedbs interface
    """

    OWNER = "wangshanshan12"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = ['testHuichuanGameMidpageV2', 'testSelectIdeaSrcId', 'testSelectMiningType']

    def setUp(self):
        """公用配置等可在这里写"""

        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"refresh_count","value":"5"}, {"key":"app_sid", "value":"test_appsid"},' \
                '{"key":"tu", "value":"test_tu"}, '\
                '{"key":"vertical_search", "value":"query1^123456|query2^12345678,cate1^123456|cate2^12345678,sub1^123456|sub2^12345678"}]}'
        
        confdict = {
            "src_num":2,
            "src_id_0":1414,
            "req_num_0":2,
            "src_id_1":1430,
            "req_num_1":4,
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
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 62)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "src_id_conf[1].src_id", 1414)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "src_id_conf[2].src_id", 1430)

        # set strategy_plugin.conf
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=62].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_status]"
                ".plugin_params.src_id_priority_list",
                "1414,1430")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=62].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_status]"
                ".plugin_params.is_set_src_id_priority", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "src_id_conf[src_id=1414].stra_desc[name=prepare].plugin_desc[plugin_name=select_mining_type].alive",1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "src_id_conf[src_id=1414].stra_desc[name=prepare].plugin_desc[plugin_name=select_mining_type].plugin_params.mining_type",1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "src_id_conf[src_id=1414].stra_desc[name=truncate].plugin_desc[plugin_name=default_show_control].alive",1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "src_id_conf[src_id=1430].stra_desc[name=truncate].plugin_desc[plugin_name=default_show_control].alive",1)

        confdict = {
                    "DYNC_calc_ad_cpm":"1",
                    "DYNC_game_midpage_select_idea_srcid":"1",
                    "DYNC_feedproxy_switch": "1"}

        self.t.feedas.setConfsValue("switches", **confdict)
        
        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"idea_id":51, "winfo_id":51, "user_id":51, "bid":9, "mining_type":1, "q_authentic":1,
                   "general_trans_info":{"src_id":[1414]}},
                  {"idea_id":52, "winfo_id":52, "user_id":52, "bid":9, "mining_type":2, "q_authentic":0,
                   "general_trans_info":{"src_id":[1414]}},
                  {"idea_id":53, "winfo_id":53, "user_id":53, "bid":12, "mining_type":3, "q_authentic":1,
                   "general_trans_info":{"src_id":[1428]}},
                  {"idea_id":54, "winfo_id":54, "user_id":54, "bid":10, "mining_type":1, "q_authentic":1,
                   "general_trans_info":{"src_id":[1414]}}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        # set idea_ctrq dict stub
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":51, "ctrq":10})
        idea_ctrq_dict.append(**{"idea_id":52, "ctrq":10})  # for MINBID_PRICE=5
        idea_ctrq_dict.append(**{"idea_id":53, "ctrq":10})
        idea_ctrq_dict.append(**{"idea_id":54, "ctrq":500})
        self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)

    def testSelectMiningType(self):
        """test Huichuan Game Midpage select mining type"""
        
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "filter adv[53] for huichuan youxi not match mining_type[3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def testHuichuanGameMidpageV2(self):
        """test Huichuan Game Midpage V2"""
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "query_sign[12158534609423826944] is fould in huichuan_game_vertical_info_dict"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "vertical_info_t sign[18215904659968610003] query[其它游戏] branch[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "vertical_info_t sign[2326068162958683423] query[休闲益智游戏] branch[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "vertical_info_t sign[17858936046663749331] query[动作游戏] branch[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testSelectIdeaSrcId(self):
        """test Huichuan Game Midpage select idea src_id"""
        
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "src_id_conf[src_id=1414].stra_desc[name=prepare].plugin_desc[plugin_name=select_mining_type].alive",0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "src_id_conf[src_id=1414].stra_desc[name=prepare].plugin_desc[plugin_name=select_idea_srcid].alive",1)
        
        confdict = {"DYNC_game_midpage_select_idea_srcid": "1"}
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.restart()
        self.t.tester.sendReq()
      
        exp_str = "filter adv[53] idea_src_id[1428] for huichuan game not match req src_id[1414]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))  
