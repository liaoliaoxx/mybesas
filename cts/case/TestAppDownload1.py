#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: maoxiaoxiao01
@copyright: Baidu Inc
@date: 2017.05.10
"""
from lib.feedasmodule.feedas_import import *
import time

class TestAppDownloadModuleCase(FeedAsCase):
    """
    AppDownload
    """
    OWNER = "maoxiaoxiao01"
    RESTART = False
    quick = []
    slow = []
    daily = []
    ignorelist = ["ALL"] # TODO: need fix

    def setUp(self):
        """公用配置等可在这里写"""
        # 本文件公用配置

        confdict = {
            "src_num":1,
            "src_id_0":1092,
            "req_num_0":2,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"",
            "shown_info":"",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:2;wbwsver:IE_explorer;wosver:"
                "windows;wbwsid:800;wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester",**confdict)

        # set idea_ctrq dict stub
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":1, "ctrq":100})
        idea_ctrq_dict.append(**{"idea_id":2, "ctrq":100})
        self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)


    def testBesAndroidAppUrlReplace(self):
        """测试Bes Android app_url"""

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_trade_id", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_use_user_trade_precise", "1")

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=truncate]."
            "plugin_desc[plugin_name=show_control].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=data_prepare]."
            "plugin_desc[plugin_name=set_status]."
            "plugin_params.is_set_src_id_priority",1)

        self.t.feedas.ModifyConfByCfmod("global_params", "bes_app_url_src_id", 1092)
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_need_trade_id_src_id", 1092)
        self.t.feedas.ModifyConfByCfmod("global_params", "docid_first_src_id", 1288)

        # set user_trade dict stub
        user_trade_dict = NewUserTrade()
        user_trade_dict.append(**{"user_id":1, "trade1":10, "trade2":100, "trade3":"[\t2000\t]"})
        user_trade_dict.append(**{"user_id":2, "trade1":20, "trade2":200, "trade3":"[\t1000\t]"})
        user_trade_dict.append(**{"user_id":3, "trade1":30, "trade2":300, "trade3":"[\t2000\t]"})
        self.t.feedas.setReloadFile(NewUserTrade, user_trade_dict)

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 1,
            "idea_id": 1, "bid": 300, "title":
                "网易和风匠心巨制[阴阳师]好玩的不要不要的手游,下载有礼相送哦~",
                "desc": "aaa", "target_url": "",  "show_url": "", "mt_id": 16511,
                "mt_json": "{'title':'网易和风匠心巨制[阴阳师]好玩的不要不要的手游,下载有礼相送哦~',"\
                    "'pictures':[{'image':'http://img3.178.com/shouyou/2016/07/15/1/"\
                    "ae879dcfabf2192037b0b6abfc35d899.jpg'},{'image':'http://img3.178.com/"\
                    "shouyou/2016/07/15/1/137bb6c9d4b227a45d07a51ebac36401.png'},"\
                    "{'image':'http://img3.178.com/shouyou/2016/07/15/1/"\
                    "4f5e6f626175776cf6461b83401e37eb.png'}],'brand':'网易游戏','monitor_url':"\
                    "'http://www.monitor.com/','app_url':'www.baidu.com','url_type':3,"\
                    "'app_version':6.6,'doc_id':'123456','apk_name':'阴阳师1.0.apk',"\
                    "'app_name':'阴阳师'}"}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "adv[1]'s jump_url : www.baidu.com"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "android_use_app_url = 1"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes src [1092], bes_trade2_id is [100]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testBesAndroidUseJumpUrl(self):
        """测试Bes andorid使用百度手机助手doc_id url"""

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_component_mt", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_feedproxy_switch", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_trade_id", "1")
        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                                                 '{"key":"refresh_count","value":"5"},' \
                                                 '{"key":"min_cpm", "value":"5100"},' \
                                                 '{"key":"fenrun_1250","value_list":[' \
                                                     '{"key":"wi","value":"1250_wi"},' \
                                                     '{"key":"fn","value":"1250_fn"},' \
                                                     '{"key":"ctk","value":"1250_ctk"},' \
                                                     '{"key":"tu","value":"1000000000614"},' \
                                                     '{"key":"tm","value":"1250_tm"},' \
                                                     '{"key":"acid","value":"1250_acid"},' \
                                                     '{"key":"sdk_v","value":"1250_sdkv"},' \
                                                     '{"key":"ssp","value":"1250_ssp"},' \
                                                     '{"key":"td","value":"1250_td"},' \
                                                     '{"key":"ch","value":"1250_ch"},' \
                                                     '{"key":"nttp","value":"1250_nttp"},' \
                                                     '{"key":"app_sid","value":"1250_appsid"}]},'\
                                                 '{"key":"fenrun_1301","value_list":[' \
                                                     '{"key":"wi","value":"1301_wi"},' \
                                                     '{"key":"fn","value":"1301_fn"},' \
                                                     '{"key":"ctk","value":"1301_ctk"},' \
                                                     '{"key":"tu","value":"455677"},' \
                                                     '{"key":"tm","value":"1301_tm"},' \
                                                     '{"key":"acid","value":"1301_acid"},' \
                                                     '{"key":"sdk_v","value":"1301_sdkv"},' \
                                                     '{"key":"ssp","value":"1301_ssp"},' \
                                                     '{"key":"td","value":"1301_td"},' \
                                                     '{"key":"ch","value":"1301_ch"},' \
                                                     '{"key":"nttp","value":"1301_nttp"},' \
                                                     '{"key":"app_sid","value":"1301_appsid"}]},' \
                                                   '{"key":"fc_mt_whitelist_new","value_list":[' \
                                                   '{"key":"mt_id_1", "value":"16511"},' \
                                                   '{"key":"mt_id_2", "value":"16511,16524"}]}]}'
        confdict = {
            "src_num":2,
            "src_id_0":1250,
            "req_num_0":1,
            "src_id_1":1301,
            "req_num_1":1,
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

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=truncate]."
            "plugin_desc[plugin_name=show_control].alive", 1)

        self.t.feedas.ModifyConfByCfmod("global_params", "bes_app_url_src_id", 1250)
        self.t.feedas.ModifyConfByCfmod("global_params", "jump_url_tu_list", 
                "1000000000614,1000000000660,1000000000670,1000000000723,1000000000792,1000000000793")
        #1000000000614在general_trans_data中设置,应该命中

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 1,
            "idea_id": 1, "bid": 300, "title":
                "网易和风匠心巨制[阴阳师]好玩的不要不要的手游,下载有礼相送哦~",
                "desc": "aaa", "target_url": "",  "show_url": "", "mt_id": 16511,
                "mt_json": "{'title':'网易和风匠心巨制[阴阳师]好玩的不要不要的手游,下载有礼相送哦~',"\
                    "'pictures':[{'image':'http://img3.178.com/shouyou/2016/07/15/1/"\
                    "ae879dcfabf2192037b0b6abfc35d899.jpg'},{'image':'http://img3.178.com/"\
                    "shouyou/2016/07/15/1/137bb6c9d4b227a45d07a51ebac36401.png'},"\
                    "{'image':'http://img3.178.com/shouyou/2016/07/15/1/"\
                    "4f5e6f626175776cf6461b83401e37eb.png'}],'brand':'网易游戏','monitor_url':"\
                    "'http://www.monitor.com/','app_url':'www.baidu.com','url_type':3,"\
                    "'app_version':6.6,'doc_id':'123456','apk_name':'阴阳师1.0.apk',"\
                    "'app_name':'阴阳师'}"}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()
    
        # tu命中list
        exp_str = 'c_str:1000000000614 is in str:1000000000614,1000000000660'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        #jump_url使用doc_id跳转手机助手的url
        exp_str = "adv[1]'s jump_url : https://mobile.baidu.com/item?docid=123456"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        #测试没有doc_id将广告删除掉 
        #将doc_id设置为空
        update = [{"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 1,
            "idea_id": 1, "bid": 300, "title":
                "网易和风匠心巨制[阴阳师]好玩的不要不要的手游,下载有礼相送哦~",
                "desc": "aaa", "target_url": "",  "show_url": "", "mt_id": 16511,
                "mt_json": "{'title':'网易和风匠心巨制[阴阳师]好玩的不要不要的手游,下载有礼相送哦~',"\
                    "'pictures':[{'image':'http://img3.178.com/shouyou/2016/07/15/1/"\
                    "ae879dcfabf2192037b0b6abfc35d899.jpg'},{'image':'http://img3.178.com/"\
                    "shouyou/2016/07/15/1/137bb6c9d4b227a45d07a51ebac36401.png'},"\
                    "{'image':'http://img3.178.com/shouyou/2016/07/15/1/"\
                    "4f5e6f626175776cf6461b83401e37eb.png'}],'brand':'网易游戏','monitor_url':"\
                    "'http://www.monitor.com/','app_url':'www.baidu.com','url_type':3,"\
                    "'app_version':6.6,'doc_id':'','apk_name':'阴阳师1.0.apk',"\
                    "'app_name':'阴阳师'}"}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.tester.sendReq()
        exp_str = 'doc_id is null'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        #json非法,广告被删除掉
        exp_str = 'cmatch[671] filter adv[1] ad_type[4], invalid json'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_set_user_trade_new(self):
        """test test_set_user_trade_new 插件"""
 
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_trade_id", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_use_meg_user_trade_new", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_call_to_meg_trade2_asp", "1")
 
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=truncate]."
            "plugin_desc[plugin_name=show_control].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=data_prepare]."
            "plugin_desc[plugin_name=set_status]."
            "plugin_params.is_set_src_id_priority", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=data_prepare]."
            "plugin_desc[plugin_name=set_user_trade_new].alive", 1)
 
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_app_url_src_id", 1092)
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_need_trade_id_src_id", 1092)
        self.t.feedas.ModifyConfByCfmod("global_params", "docid_first_src_id", 1288)
        self.t.feedas.ModifyConfByCfmod("global_params", "use_meg_user_trade_srcids_new", 1092)
 
        # set user_trade dict stub
        user_trade_dict = UserTradeMegNew()
        user_trade_dict.append(**{"user_id":1, "trade1":10, "trade2":100, \
                            "trade3":"[\t2000\t1000\t]", "trade1_name":"100"})
        user_trade_dict.append(**{"user_id":2, "trade1":20, "trade2":200, \
                            "trade3":"[\t1000\t]", "trade1_name":"200"})
        user_trade_dict.append(**{"user_id":3, "trade1":30, "trade2":300, \
                            "trade3":"[\t2000\t]", "trade1_name":"300"})
        self.t.feedas.setReloadFile(user_trade, user_trade_dict)
        
        self.t.feedas.setReloadFile(UserTradeMegNew, user_trade_dict)
 
        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 1,
            "idea_id": 1, "bid": 300, "title":
                "adv_title",
                "desc": "aaa", "target_url": "", "show_url": "", "mt_id": 16511,
                "mt_json": "{'title':'title',"\
                    "'pictures':[{'image':'http://img3.178.com/shouyou/2016/07/15/1/"\
                    "ae879dcfabf2192037b0b6abfc35d899.jpg'},{'image':'http://img3.178.com/"\
                    "shouyou/2016/07/15/1/137bb6c9d4b227a45d07a51ebac36401.png'},"\
                    "{'image':'http://img3.178.com/shouyou/2016/07/15/1/"\
                    "4f5e6f626175776cf6461b83401e37eb.png'}],'brand':'adv_brand','monitor_url':"\
                    "'http://www.monitor.com/','app_url':'www.baidu.com','url_type':3,"\
                    "'app_version':6.6,'doc_id':'123456','apk_name':'app1.0.apk',"\
                    "'app_name':'app_name'}",
                "entity_list": [{"entity_tag": "钢铁侠", "entity_sign": 18072055490493333711, "score": 0.1},
                                {"entity_tag": "漫威", "entity_sign": 18360611365036490752, "score": 0.1}],
                },
        ]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
 
        self.t.feedas.restart()
        self.t.tester.sendReq()
                   
        exp_str = "step into set_meg_user_trade_new plugin"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "meg_user_trade_new adv[1] user_id[1] trade1_meg[10] trade2_meg[100] trade1_meg_name[100]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[1] call to meg_trade[100]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "tianlu add trade1_meg[10], trade1_meg_name[100]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "tianlu add dislike_qianka_trade1_meg[10], dislike_qianka_trade1_meg_name[100]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "tianlu set dislike_qianka_feed_ad_entity_tag[钢铁侠,漫威]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_adv_user_trade_v2(self):
        """test adv_user_trade_v2"""

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_trade_id", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_use_meg_user_trade_new", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_call_to_meg_trade2_asp", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_use_meg_user_trade_v2", "1")

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=truncate]."
            "plugin_desc[plugin_name=show_control].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=data_prepare]."
            "plugin_desc[plugin_name=set_status]."
            "plugin_params.is_set_src_id_priority", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=data_prepare]."
            "plugin_desc[plugin_name=set_user_trade_new].alive", 1)

        self.t.feedas.ModifyConfByCfmod("global_params", "bes_app_url_src_id", 1092)
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_need_trade_id_src_id", 1092)
        self.t.feedas.ModifyConfByCfmod("global_params", "docid_first_src_id", 1288)
        self.t.feedas.ModifyConfByCfmod("global_params", "use_meg_user_trade_srcids_new", 1092)

        # set user_trade dict stub
        user_trade_dict = UserTradeMegNew()
        user_trade_dict.append(**{"user_id":1, "trade1":10, "trade2":100, \
                            "trade3":"[\t2000\t1000\t]", "trade1_name":"100"})
        user_trade_dict.append(**{"user_id":2, "trade1":20, "trade2":200, \
                            "trade3":"[\t1000\t]", "trade1_name":"200"})
        user_trade_dict.append(**{"user_id":3, "trade1":30, "trade2":300, \
                            "trade3":"[\t2000\t]", "trade1_name":"300"})
        self.t.feedas.setReloadFile(user_trade, user_trade_dict)
        
        self.t.feedas.setReloadFile(UserTradeMegNew, user_trade_dict)

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 1,
            "idea_id": 1, "bid": 300, "title":
                "adv_title",
                "desc": "aaa", "target_url": "", "show_url": "", "mt_id": 16511,
                "mt_json": "{'title':'title',"\
                    "'pictures':[{'image':'http://img3.178.com/shouyou/2016/07/15/1/"\
                    "ae879dcfabf2192037b0b6abfc35d899.jpg'},{'image':'http://img3.178.com/"\
                    "shouyou/2016/07/15/1/137bb6c9d4b227a45d07a51ebac36401.png'},"\
                    "{'image':'http://img3.178.com/shouyou/2016/07/15/1/"\
                    "4f5e6f626175776cf6461b83401e37eb.png'}],'brand':'adv_brand','monitor_url':"\
                    "'http://www.monitor.com/','app_url':'www.baidu.com','url_type':3,"\
                    "'app_version':6.6,'doc_id':'123456','apk_name':'app1.0.apk',"\
                    "'app_name':'app_name'}",
                "entity_list": [{"entity_tag": "钢铁侠", "entity_sign": 18072055490493333711, "score": 0.1},
                                {"entity_tag": "漫威", "entity_sign": 18360611365036490752, "score": 0.1}],
            },
        ]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "meg_user_trade_new adv[1] user_id[1] trade1_meg[10] trade2_meg[100] trade1_meg_name[100]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes src [1092], bes_trade_id v2 is [100]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_default_user_trade(self):
        """test default_user_trade"""

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_trade_id", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_use_meg_user_trade_new", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_call_to_meg_trade2_asp", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_use_meg_user_trade_v2", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_default_bes_trade_id", "1")

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=truncate]."
            "plugin_desc[plugin_name=show_control].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=data_prepare]."
            "plugin_desc[plugin_name=set_status]."
            "plugin_params.is_set_src_id_priority", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=data_prepare]."
            "plugin_desc[plugin_name=set_user_trade_new].alive", 1)

        self.t.feedas.ModifyConfByCfmod("global_params", "bes_app_url_src_id", 1092)
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_need_trade_id_src_id", 1092)
        self.t.feedas.ModifyConfByCfmod("global_params", "docid_first_src_id", 1288)
        self.t.feedas.ModifyConfByCfmod("global_params", "use_meg_user_trade_srcids_new", 1092)

        # set user_trade dict stub
        user_trade_dict = UserTradeMegNew()
        user_trade_dict.append(**{"user_id":2, "trade1":20, "trade2":200, \
                            "trade3":"[\t1000\t]", "trade1_name":"200"})
        user_trade_dict.append(**{"user_id":3, "trade1":30, "trade2":300, \
                            "trade3":"[\t2000\t]", "trade1_name":"300"})
        self.t.feedas.setReloadFile(user_trade, user_trade_dict)
        self.t.feedas.setReloadFile(UserTradeMegNew, user_trade_dict)

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 1,
            "idea_id": 1, "bid": 300, "title":
                "adv_title",
                "desc": "aaa", "target_url": "", "show_url": "", "mt_id": 16511,
                "mt_json": "{'title':'title',"\
                    "'pictures':[{'image':'http://img3.178.com/shouyou/2016/07/15/1/"\
                    "ae879dcfabf2192037b0b6abfc35d899.jpg'},{'image':'http://img3.178.com/"\
                    "shouyou/2016/07/15/1/137bb6c9d4b227a45d07a51ebac36401.png'},"\
                    "{'image':'http://img3.178.com/shouyou/2016/07/15/1/"\
                    "4f5e6f626175776cf6461b83401e37eb.png'}],'brand':'adv_brand','monitor_url':"\
                    "'http://www.monitor.com/','app_url':'www.baidu.com','url_type':3,"\
                    "'app_version':6.6,'doc_id':'123456','apk_name':'app1.0.apk',"\
                    "'app_name':'app_name'}",
                "entity_list": [{"entity_tag": "钢铁侠", "entity_sign": 18072055490493333711, "score": 0.1},
                                {"entity_tag": "漫威", "entity_sign": 18360611365036490752, "score": 0.1}],
            },
            {"user_id": 2, "plan_id": 2, "unit_id": 2, "winfo_id": 2,
            "idea_id": 2, "bid": 300, "title":
                "adv_title",
                "desc": "aaa", "target_url": "", "show_url": "", "mt_id": 16511,
                "mt_json": "{'title':'title',"\
                    "'pictures':[{'image':'http://img3.178.com/shouyou/2016/07/15/1/"\
                    "ae879dcfabf2192037b0b6abfc35d899.jpg'},{'image':'http://img3.178.com/"\
                    "shouyou/2016/07/15/1/137bb6c9d4b227a45d07a51ebac36401.png'},"\
                    "{'image':'http://img3.178.com/shouyou/2016/07/15/1/"\
                    "4f5e6f626175776cf6461b83401e37eb.png'}],'brand':'adv_brand','monitor_url':"\
                    "'http://www.monitor.com/','app_url':'www.baidu.com','url_type':3,"\
                    "'app_version':6.6,'doc_id':'123456','apk_name':'app1.0.apk',"\
                    "'app_name':'app_name'}",
                "entity_list": [{"entity_tag": "钢铁侠", "entity_sign": 18072055490493333711, "score": 0.1},
                                {"entity_tag": "漫威", "entity_sign": 18360611365036490752, "score": 0.1}],
            },
        ]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "\"bes_trade_id\":100000"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def test_adv_user_trade_v3(self):
        """test adv_user_trade_v3"""

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_trade_id", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_use_meg_user_trade_new", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_call_to_meg_trade2_asp", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_use_meg_user_trade_v2", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_set_user_trade_new", "1")

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=truncate]."
            "plugin_desc[plugin_name=show_control].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=data_prepare]."
            "plugin_desc[plugin_name=set_status]."
            "plugin_params.is_set_src_id_priority", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=data_prepare]."
            "plugin_desc[plugin_name=set_user_trade_new].alive", 1)

        self.t.feedas.ModifyConfByCfmod("global_params", "bes_app_url_src_id", 1092)
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_need_trade_id_src_id", 1092)
        self.t.feedas.ModifyConfByCfmod("global_params", "docid_first_src_id", 1288)
        self.t.feedas.ModifyConfByCfmod("global_params", "use_meg_user_trade_srcids_new", 1092)

        # set user_trade dict stub
        user_trade_dict = UserTradeMegNew()
        user_trade_dict.append(**{"user_id":1, "trade1":10, "trade2":100, \
                            "trade3":"[\t2000\t1000\t]", "trade1_name":"100"})
        user_trade_dict.append(**{"user_id":2, "trade1":20, "trade2":200, \
                            "trade3":"[\t1000\t]", "trade1_name":"200"})
        user_trade_dict.append(**{"user_id":3, "trade1":30, "trade2":300, \
                            "trade3":"[\t2000\t]", "trade1_name":"300"})
        self.t.feedas.setReloadFile(user_trade, user_trade_dict)
        
        self.t.feedas.setReloadFile(UserTradeMegNew, user_trade_dict)

        bes_meg_user_trade_new_dict = BesMegUserTradeNewDict()
        bes_meg_user_trade_new_dict.append(**{"user_id":4, "trade1":40, "trade2":400, \
                            "trade3":"[\t2000\t1000\t]", "trade1_name":"400"})
        self.t.feedas.setReloadFile(BesMegUserTradeNewDict, bes_meg_user_trade_new_dict)

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 4, "plan_id": 4, "unit_id": 4, "winfo_id": 4,
            "idea_id": 4, "bid": 300, "title":
                "adv_title",
                "desc": "aaa", "target_url": "", "show_url": "", "mt_id": 16511,
                "mt_json": "{'title':'title',"\
                    "'pictures':[{'image':'http://img3.178.com/shouyou/2016/07/15/1/"\
                    "ae879dcfabf2192037b0b6abfc35d899.jpg'},{'image':'http://img3.178.com/"\
                    "shouyou/2016/07/15/1/137bb6c9d4b227a45d07a51ebac36401.png'},"\
                    "{'image':'http://img3.178.com/shouyou/2016/07/15/1/"\
                    "4f5e6f626175776cf6461b83401e37eb.png'}],'brand':'adv_brand','monitor_url':"\
                    "'http://www.monitor.com/','app_url':'www.baidu.com','url_type':3,"\
                    "'app_version':6.6,'doc_id':'123456','apk_name':'app1.0.apk',"\
                    "'app_name':'app_name'}",
                "entity_list": [{"entity_tag": "钢铁侠", "entity_sign": 18072055490493333711, "score": 0.1},
                                {"entity_tag": "漫威", "entity_sign": 18360611365036490752, "score": 0.1}],
            },
        ]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "feedas: meg_user_trade_new dict not found user_id[4]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "feedas: bes_meg_user_trade_new adv[4] user_id[4] trade1_meg[40] trade2_meg[400] trade1_meg_name[400]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes src [1092], bes_trade_id v2 is [400]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_add_customer_id(self):
        """test add customer_id"""

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_trade_id", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_use_meg_user_trade_new", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_call_to_meg_trade2_asp", "1")

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=truncate]."
            "plugin_desc[plugin_name=show_control].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=data_prepare]."
            "plugin_desc[plugin_name=set_status]."
            "plugin_params.is_set_src_id_priority", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=data_prepare]."
            "plugin_desc[plugin_name=set_user_trade_new].alive", 1)

        self.t.feedas.ModifyConfByCfmod("global_params", "bes_app_url_src_id", 1092)
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_need_trade_id_src_id", 1092)
        self.t.feedas.ModifyConfByCfmod("global_params", "docid_first_src_id", 1288)
        self.t.feedas.ModifyConfByCfmod("global_params", "use_meg_user_trade_srcids_new", 1092)

        # set user_trade dict stub
        user_trade_dict = UserTradeMegNew()
        user_trade_dict.append(**{"user_id":1, "trade1":10, "trade2":100, \
                            "trade3":"[\t2000\t1000\t]", "trade1_name":"100"})
        user_trade_dict.append(**{"user_id":2, "trade1":20, "trade2":200, \
                            "trade3":"[\t1000\t]", "trade1_name":"200"})
        user_trade_dict.append(**{"user_id":3, "trade1":30, "trade2":300, \
                            "trade3":"[\t2000\t]", "trade1_name":"300"})
        self.t.feedas.setReloadFile(user_trade, user_trade_dict)

        self.t.feedas.setReloadFile(UserTradeMegNew, user_trade_dict)

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 1,
            "idea_id": 1, "bid": 300, "title":
                "adv_title", "entity_id": 369,
                "desc": "aaa", "target_url": "", "show_url": "", "mt_id": 16511,
                "mt_json": "{'title':'title',"\
                    "'pictures':[{'image':'http://img3.178.com/shouyou/2016/07/15/1/"\
                    "ae879dcfabf2192037b0b6abfc35d899.jpg'},{'image':'http://img3.178.com/"\
                    "shouyou/2016/07/15/1/137bb6c9d4b227a45d07a51ebac36401.png'},"\
                    "{'image':'http://img3.178.com/shouyou/2016/07/15/1/"\
                    "4f5e6f626175776cf6461b83401e37eb.png'}],'brand':'adv_brand','monitor_url':"\
                    "'http://www.monitor.com/','app_url':'www.baidu.com','url_type':3,"\
                    "'app_version':6.6,'doc_id':'369','apk_name':'app1.0.apk',"\
                    "'app_name':'app_name'}",
                "entity_list": [{"entity_tag": "钢铁侠", "entity_sign": 18072055490493333711, "score": 0.1},
                                {"entity_tag": "漫威", "entity_sign": 18360611365036490752, "score": 0.1}],
                },
        ]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_add_customer_id_and_doc_id", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_get_enetity_id_from_proxy", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_style_plugin_manager_upgrade", "1")

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "tianlu add customer_id[369]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "tianlu add doc_id[369]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testTransferIsShowCommentNew(self):
        """test transfer is_show_comment new"""
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_trade_id", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_use_meg_user_trade_new", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_call_to_meg_trade2_asp", "1")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=truncate]."
            "plugin_desc[plugin_name=show_control].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=data_prepare]."
            "plugin_desc[plugin_name=set_status]."
            "plugin_params.is_set_src_id_priority", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=data_prepare]."
            "plugin_desc[plugin_name=set_user_trade_new].alive", 1)
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_app_url_src_id", 1092)
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_need_trade_id_src_id", 1092)
        self.t.feedas.ModifyConfByCfmod("global_params", "docid_first_src_id", 1288)
        self.t.feedas.ModifyConfByCfmod("global_params", "use_meg_user_trade_srcids_new", 1092)
        # set user_trade dict stub
        user_trade_dict = UserTradeMegNew()
        user_trade_dict.append(**{"user_id":777, "trade1":77, "trade2":77, \
                            "trade3":"[\t2000\t]", "trade1_name":"300"})
        user_trade_dict.append(**{"user_id":888, "trade1":88, "trade2":88, \
                            "trade3":"[\t2000\t]", "trade1_name":"300"})
        user_trade_dict.append(**{"user_id":999, "trade1":99, "trade2":99, \
                            "trade3":"[\t2000\t]", "trade1_name":"300"})
        self.t.feedas.setReloadFile(user_trade, user_trade_dict)
        self.t.feedas.setReloadFile(UserTradeMegNew, user_trade_dict)
        comment_user_blacklist_dict = CommentUserBlacklistDict()
        comment_user_blacklist_dict.append(**{"user_id":888})
        comment_user_blacklist_dict.append(**{"user_id":999})
        comment_trade_blacklist_dict = CommentTradeBlacklistDict()
        comment_trade_blacklist_dict.append(**{"trade2":99})
        self.t.feedas.setReloadFile(CommentUserBlacklistDict, comment_user_blacklist_dict)
        self.t.feedas.setReloadFile(CommentTradeBlacklistDict, comment_trade_blacklist_dict)
        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 777, "plan_id": 1, "unit_id": 1, "winfo_id": 1,
            "idea_id": 1, "bid": 300, "title":
                "adv_title", "entity_id": 369,
                "desc": "aaa", "target_url": "", "show_url": "", "mt_id": 16511,
                "mt_json": "{'title':'title',"\
                    "'pictures':[{'image':'http://img3.178.com/shouyou/2016/07/15/1/"\
                    "ae879dcfabf2192037b0b6abfc35d899.jpg'},{'image':'http://img3.178.com/"\
                    "shouyou/2016/07/15/1/137bb6c9d4b227a45d07a51ebac36401.png'},"\
                    "{'image':'http://img3.178.com/shouyou/2016/07/15/1/"\
                    "4f5e6f626175776cf6461b83401e37eb.png'}],'brand':'adv_brand','monitor_url':"\
                    "'http://www.monitor.com/','app_url':'www.baidu.com','url_type':3,"\
                    "'app_version':6.6,'doc_id':'369','apk_name':'app1.0.apk',"\
                    "'app_name':'app_name'}",
                "entity_list": [{"entity_tag": "钢铁侠", "entity_sign": 18072055490493333711, "score": 0.1},
                                {"entity_tag": "漫威", "entity_sign": 18360611365036490752, "score": 0.1}],
                },
        ]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_get_enetity_id_from_proxy", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_style_plugin_manager_upgrade", "1")
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "trade2_meg[77] does not hit blacklist, user_id[777] does not hit blacklist, set is_show_comment=1"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        update = [{"user_id": 888, "plan_id": 1, "unit_id": 1, "winfo_id": 1,
            "idea_id": 1, "bid": 300, "title":
                "adv_title", "entity_id": 369,
                "desc": "aaa", "target_url": "", "show_url": "", "mt_id": 16511,
                "mt_json": "{'title':'title',"\
                    "'pictures':[{'image':'http://img3.178.com/shouyou/2016/07/15/1/"\
                    "ae879dcfabf2192037b0b6abfc35d899.jpg'},{'image':'http://img3.178.com/"\
                    "shouyou/2016/07/15/1/137bb6c9d4b227a45d07a51ebac36401.png'},"\
                    "{'image':'http://img3.178.com/shouyou/2016/07/15/1/"\
                    "4f5e6f626175776cf6461b83401e37eb.png'}],'brand':'adv_brand','monitor_url':"\
                    "'http://www.monitor.com/','app_url':'www.baidu.com','url_type':3,"\
                    "'app_version':6.6,'doc_id':'369','apk_name':'app1.0.apk',"\
                    "'app_name':'app_name'}",
                "entity_list": [{"entity_tag": "钢铁侠", "entity_sign": 18072055490493333711, "score": 0.1},
                                {"entity_tag": "漫威", "entity_sign": 18360611365036490752, "score": 0.1}],
                },
        ]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "trade2_meg[88] does not hit blacklist, user_id[888] hits blacklist, set is_show_comment=0"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        update = [{"user_id": 999, "plan_id": 1, "unit_id": 1, "winfo_id": 1,
            "idea_id": 1, "bid": 300, "title":
                "adv_title", "entity_id": 369,
                "desc": "aaa", "target_url": "", "show_url": "", "mt_id": 16511,
                "mt_json": "{'title':'title',"\
                    "'pictures':[{'image':'http://img3.178.com/shouyou/2016/07/15/1/"\
                    "ae879dcfabf2192037b0b6abfc35d899.jpg'},{'image':'http://img3.178.com/"\
                    "shouyou/2016/07/15/1/137bb6c9d4b227a45d07a51ebac36401.png'},"\
                    "{'image':'http://img3.178.com/shouyou/2016/07/15/1/"\
                    "4f5e6f626175776cf6461b83401e37eb.png'}],'brand':'adv_brand','monitor_url':"\
                    "'http://www.monitor.com/','app_url':'www.baidu.com','url_type':3,"\
                    "'app_version':6.6,'doc_id':'369','apk_name':'app1.0.apk',"\
                    "'app_name':'app_name'}",
                "entity_list": [{"entity_tag": "钢铁侠", "entity_sign": 18072055490493333711, "score": 0.1},
                                {"entity_tag": "漫威", "entity_sign": 18360611365036490752, "score": 0.1}],
                },
        ]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "trade2_meg[99] hits blacklist, set is_show_comment=0"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
