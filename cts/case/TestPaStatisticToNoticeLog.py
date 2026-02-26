#!/usr/bin/env python
# -*- coding:gbk -*-
"""
@author: mengwenlin
@copyright:Baidu Inc
@date: 2021.01.20
"""
from lib.feedasmodule.feedas_import import *

class TestPaStatisticToNoticeLog(FeedAsCase):
    """test pa statistic to notice log"""
    OWNER = "mengwenlin"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """ set up env """
        confdict = {
                    "DYNC_calc_ad_cpm": "1",
                    "DYNC_ignore_provider":"1",
                    "DYNC_component_mt": "1",
                    "DYNC_add_eshop_type": "1",
                    "DYNC_pa_in_asp_response": "1",
                    "DYNC_pa_notice_add_matchtype_adtype": "1"
                    }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].product_type", "5")

        self.t.feedas.ModifyConfByCfmod("show_control_exp", \
                                        "show_src_exp_conf[src_id=1288].exper[exper_id=0].truncate_num", \
                                        6)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "src_id_conf[1].src_id", 1288)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
                                        "gid_conf[gid=1].stra_desc[name=data_prepare]" \
                                        ".plugin_desc[plugin_name=set_status].alive",
                                        1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
                                        "gid_conf[gid=1].stra_desc[name=data_prepare]" \
                                        ".plugin_desc[plugin_name=set_status].plugin_params.is_set_src_id_priority", \
                                        1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
                                        "gid_conf[gid=1].stra_desc[name=data_prepare]" \
                                        ".plugin_desc[plugin_name=set_status].plugin_params.src_id_priority_list", \
                                        '1288')
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
                                        "src_id_conf[src_id=1288].stra_desc[name=truncate]" \
                                        ".plugin_desc[plugin_name=default_show_control].alive", \
                                        1)

    def testPaStatisticToNoticeLog(self):
        """test pa to notice log"""
        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                             '{"key":"refresh_count","value":"5"},' \
                             '{"key":"min_cpm", "value":"0.003"},' \
                             '{"key":"fenrun_1288","value_list":[' \
                             '{"key":"tu","value":"1288_tu"},' \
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
                             '{"key":"app_sid","value":"1288_appsid"}]},' \
                             '{"key":"fc_mt_whitelist_new","value_list":[' \
                             '{"key":"mt_id_1", "value":"3177"},' \
                             '{"key":"mt_id_2", "value":"3177,3177"}]}]}'

        confdict = {"src_num":1,
                    "src_id_0":1288,
                    "req_num_0":3,
                    "passport":987654321,
                    "refer":"https://xianzhao.refer",
                    "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
                    "general_trans_data":general_trans_data,
                    "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                                "wnettype:2;ua:hewu_ua_11;" \
                                "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                                "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        # set bsstub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 1, "idea_id": 1, "bid": 300,
                   "title":"title_1_#{商圈}位于#{行政区}", "desc":"baichuan ads desc", "ad_type": 5001,
                   "target_url":"https://www.baidu.com",
                   "show_url":"www.baidu.com",
                   "mt_id": 2, "mt_json": "{'brand':'珍爱网','desc':'abc',\
                    'url':'http://m.zhenai.com/from.do?channelId\u003d903251\u0026subChannelId\u003d258914',\
                    'pictures':[{'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}]}",
                   "general_trans_info":{"has_league": 1, "app_info": "test_app_info",
                    "eshop_type": "3-1"}, "pa_match_type": 1},
                    {"user_id": 2, "plan_id": 2, "unit_id": 2, "winfo_id": 2, "idea_id": 2, "bid": 300,
                    "title":"title_123456", "desc":"baichuan ads desc", "ad_type": 1000,
                    "target_url":"https://www.baidu.com",
                    "show_url":"www.baidu.com",
                    "mt_id": 2, "mt_json": "{'brand':'xxx','desc':'abc',\
                    'url':'http://m.zhenai.com/from.do?channelId\u003d903251\u0026subChannelId\u003d258914',\
                    'pictures':[{'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}]}",
                      "general_trans_info":{"has_league": 1, "app_info": "test_app_info"}, "pa_match_type": 14
                    }
                  ]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        AssertFalse(self.t.checker.checkFatal())

        exp_str = "pa_ma_cnt=1|0|0|0|0|1|#14|1|0|0|0|0|"
        AssertTrue(self.t.checker.checkNoticeLogfromStr(exp_str))

    def testPaOriTitleToAspLog(self):
        """test pa ori title to asp log"""
        confdict = {"DYNC_pa_add_ori_idea_title": "1"}
        self.t.feedas.setConfsValue("switches", **confdict)
        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                             '{"key":"refresh_count","value":"5"},' \
                             '{"key":"min_cpm", "value":"0.003"},' \
                             '{"key":"fenrun_1288","value_list":[' \
                             '{"key":"tu","value":"1288_tu"},' \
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
                             '{"key":"app_sid","value":"1288_appsid"}]},' \
                             '{"key":"fc_mt_whitelist_new","value_list":[' \
                             '{"key":"mt_id_1", "value":"3177"},' \
                             '{"key":"mt_id_2", "value":"3177,3177"}]}]}'

        confdict = {"src_num":1,
                    "src_id_0":1288,
                    "req_num_0":3,
                    "passport":987654321,
                    "refer":"https://xianzhao.refer",
                    "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
                    "general_trans_data":general_trans_data,
                    "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                                "wnettype:2;ua:hewu_ua_11;" \
                                "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                                "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        # set bsstub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 1, "idea_id": 1, "bid": 300,
                   "title":"title_1_#{商圈}位于#{行政区}", "desc":"baichuan ads desc", "ad_type": 5001,
                   "target_url":"https://www.baidu.com",
                   "show_url":"www.baidu.com",
                   "mt_id": 2, "mt_json": "{'brand':'珍爱网','desc':'abc',\
                    'url':'http://m.zhenai.com/from.do?channelId\u003d903251\u0026subChannelId\u003d258914',\
                    'pictures':[{'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}]}",
                   "general_trans_info":{"has_league": 1, "app_info": "test_app_info",
                                         "eshop_type": "3-1", "pa_ori_idea_title": "${prod}xxx"}, "pa_match_type": 1},
                  {"user_id": 2, "plan_id": 2, "unit_id": 2, "winfo_id": 2, "idea_id": 2, "bid": 300,
                   "title":"title_123456", "desc":"baichuan ads desc", "ad_type": 1000,
                   "target_url":"https://www.baidu.com",
                   "show_url":"www.baidu.com",
                   "mt_id": 2, "mt_json": "{'brand':'xxx','desc':'abc',\
                    'url':'http://m.zhenai.com/from.do?channelId\u003d903251\u0026subChannelId\u003d258914',\
                    'pictures':[{'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}]}",
                   "general_trans_info":{"has_league": 1, "app_info": "test_app_info"}, "pa_match_type": 14
                   }
                  ]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        AssertFalse(self.t.checker.checkFatal())
        expect_strs = ["feedproxy get pa_ori_idea_title[${prod}xxx]",
                       "set pa_ori_idea_title[${prod}xxx]"
                       ]
        for s in expect_strs:
            print s
            AssertTrue(self.t.checker.checkWfLogfromStr(s))

    def testPaOriTitleToAspLogWithDefaultValue(self):
        """test pa ori title to asp log with default value"""
        confdict = {"DYNC_pa_add_ori_idea_title": "1"}
        self.t.feedas.setConfsValue("switches", **confdict)
        confdict = {"DYNC_pa_set_default_asq_title": "1"}
        self.t.feedas.setConfsValue("switches", **confdict)
        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                             '{"key":"refresh_count","value":"5"},' \
                             '{"key":"min_cpm", "value":"0.003"},' \
                             '{"key":"fenrun_1288","value_list":[' \
                             '{"key":"tu","value":"1288_tu"},' \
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
                             '{"key":"app_sid","value":"1288_appsid"}]},' \
                             '{"key":"fc_mt_whitelist_new","value_list":[' \
                             '{"key":"mt_id_1", "value":"3177"},' \
                             '{"key":"mt_id_2", "value":"3177,3177"}]}]}'

        confdict = {"src_num":1,
                    "src_id_0":1288,
                    "req_num_0":3,
                    "passport":987654321,
                    "refer":"https://xianzhao.refer",
                    "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
                    "general_trans_data":general_trans_data,
                    "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                                "wnettype:2;ua:hewu_ua_11;" \
                                "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                                "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        # set bsstub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 1, "idea_id": 1, "bid": 300,
                   "title":"title_of_iphone", "desc":"baichuan ads desc", "ad_type": 5001,
                   "target_url":"https://www.baidu.com",
                   "show_url":"www.baidu.com",
                   "mt_id": 2, "mt_json": "{'brand':'abc','desc':'abc',\
                    'url':'http://m.abc.com/from.do?channelId\u003d903251\u0026subChannelId\u003d258914',\
                    'pictures':[{'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}]}",
                   "general_trans_info":{"has_league": 1, "app_info": "test_app_info",
                                         "eshop_type": "3-1", "pa_ori_idea_title": "title_of_${prod}"}, 
                   "pa_match_type": 1}
                  ]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        AssertFalse(self.t.checker.checkFatal())
        expect_strs = [
                "feedproxy get pa_ori_idea_title[title_of_${prod}]",
                "adv idea_id[1] set default pa_ori_idea_title from asq_title[title_of_iphone]",
                "set pa_ori_idea_title[title_of_${prod}]"
                ]
        for s in expect_strs:
            print s
            AssertTrue(self.t.checker.checkWfLogfromStr(s))

    def testAsqTitleToPaOriTitle(self):
        """test asq title to pa ori title"""
        confdict = {"DYNC_pa_set_default_asq_title": "1"}
        self.t.feedas.setConfsValue("switches", **confdict)
        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                             '{"key":"refresh_count","value":"5"},' \
                             '{"key":"min_cpm", "value":"0.003"},' \
                             '{"key":"fenrun_1288","value_list":[' \
                             '{"key":"tu","value":"1288_tu"},' \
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
                             '{"key":"app_sid","value":"1288_appsid"}]},' \
                             '{"key":"fc_mt_whitelist_new","value_list":[' \
                             '{"key":"mt_id_1", "value":"3177"},' \
                             '{"key":"mt_id_2", "value":"3177,3177"}]}]}'

        confdict = {"src_num":1,
                    "src_id_0":1288,
                    "req_num_0":3,
                    "passport":987654321,
                    "refer":"https://xianzhao.refer",
                    "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
                    "general_trans_data":general_trans_data,
                    "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                                "wnettype:2;ua:hewu_ua_11;" \
                                "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                                "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        # set bsstub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 1, "idea_id": 1, "bid": 300,
                   "title":"title_of_iphone", "desc":"baichuan ads desc", "ad_type": 5001,
                   "target_url":"https://www.baidu.com",
                   "show_url":"www.baidu.com",
                   "mt_id": 2, "mt_json": "{'brand':'abc','desc':'abc',\
                    'url':'http://m.abc.com/from.do?channelId\u003d903251\u0026subChannelId\u003d258914',\
                    'pictures':[{'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}]}",
                   "general_trans_info":{"has_league": 1, "app_info": "test_app_info",
                                         "eshop_type": "3-1", "pa_ori_idea_title": "title_of_${prod}"}, 
                   "pa_match_type": 1}
                  ]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        AssertFalse(self.t.checker.checkFatal())
        expect_strs = [
                "adv idea_id[1] set default pa_ori_idea_title from asq_title[title_of_iphone]",
                ]
        for s in expect_strs:
            print s
            AssertTrue(self.t.checker.checkWfLogfromStr(s))

