#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: wangbo25
@copyright: Baidu Inc
@date: 2018.07.11
"""
from lib.feedasmodule.feedas_import import *
import time

class TestFeedProxyRequestMediaInfo(FeedAsCase):
    """
    feedproxy request media info
    """
    OWNER = "wangbo25"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """公用配置等可在这里写"""
        # 本文件公用配置
        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"refresh_count","value":"5"}, {"key":"app_sid", "value":"test_appsid"},' \
                '{"key":"tu", "value":"test_tu"}, ' \
                '{"key":"app_trade1","value":"1001"},' \
                '{"key":"app_trade2","value":"1002"},' \
                '{"key":"site_trade","value":"1003"},' \
                '{"key": "fenrun_1301", "value_list":[' \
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
                    '{"key":"nttp","value":"2"},' \
                    '{"key":"app_trade1","value":"1001"},' \
                    '{"key":"app_trade2","value":"1002"},' \
                    '{"key":"site_trade","value":"1003"},' \
                    '{"key":"app_sid","value":"1301_appsid"}]},' \
                '{"key":"fc_mt_whitelist_new","value_list":[' \
                '{"key":"mt_id_1", "value":"3177"},' \
                '{"key":"mt_id_2", "value":"3177,16524"}]}]}'

        confdict = {
            "src_num":1,
            "src_id_0":1301,
            "req_num_0":3,
            "passport":987654321,
            "ui_url":"https://www.baidu.com",
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "shown_info":"",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                    "wnettype:2;ua:hewu_ua_11;" \
                    "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                    "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_component_mt", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_feedproxy_switch", "1")


    def testFeedProxyMediaInfo(self):
        """测试FeedProxy传递media_info"""
        confdict = {"DYNC_feedproxy_switch":"1",
                    "DYNC_bes_media_info":"1",
                    "DYNC_add_bes_field":"1",
                    "DYNC_add_bes_related_field":"1"}
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("enable_feedproxy", "yes")

        feedproxydata = FeedAsFeedProxyStubData() 
        update = [{"idea_id":111, "bid":4200, "ad_type":188},
                  {"idea_id":222, "bid":2, "ad_type":188},
                  {"idea_id":333, "bid":2, "ad_type":188}]
        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)
        
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "feedproxy is go on"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "media_info ttp[2] app_trade1[1001] app_trade2[1002] site_trade[1003] media_url[https://www.baidu.com]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "get media_cate[0] media_name[]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testFeedProxyMediaInfoReture(self):
        """测试FeedProxy传递media_info"""
        confdict = {"DYNC_feedproxy_switch":"1",
                    "DYNC_bes_media_info":"1",
                    "DYNC_add_bes_field":"1",
                    "DYNC_add_bes_related_field":"1"}
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("enable_feedproxy", "yes")

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=truncate].plugin_desc[plugin_name=show_control].alive", 1)

        feedproxydata = FeedAsFeedProxyStubData() 
        update = [{"idea_id":111, "bid":4200, "ad_type":188, "media_category":2001, "media_name":"baidu"},
                  {"idea_id":222, "bid":2, "ad_type":188, "media_category":2001, "media_name":"baidu"},
                  {"idea_id":333, "bid":2, "ad_type":188, "media_category":2001, "media_name":"baidu"}]
        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)
        
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "feedproxy is go on"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "media_info ttp[2] app_trade1[1001] app_trade2[1002] site_trade[1003] media_url[https://www.baidu.com]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "get media_cate[2001] media_name[baidu]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "set asplog media_cate[2001] media_name[baidu]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testBesMediaGroupMapping(self):
        """ test mapping bes_media_group to app_trade1 """

        confdict = {
            "adx_req_trans":"{\"id\":\"123\",\"adslot\":[ \
                    {\"adinfo\":{\"context\":{\"mediumGroup\":11, \"sceneGroup\":1111}}}, \
                    {\"adinfo\":{\"context\":{\"mediumGroup\":22, \"sceneGroup\":2222}}}, \
                    {\"adinfo\":{\"context\":{\"mediumGroup\":33, \"sceneGroup\":3333}}} \
            ]}",
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        confdict = {"DYNC_feedproxy_switch":"1",
                    "DYNC_bes_media_info":"1",
                    "DYNC_add_bes_field":"1",
                    "DYNC_add_bes_related_field":"1",
                    "DYNC_add_adx_trans":"1",
                    "DYNC_adx_blacklist_info":"1",
                    "DYNC_enable_bes_media_group_mapping":"1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("enable_feedproxy", "yes")

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=truncate].plugin_desc[plugin_name=show_control].alive", 1)

        feedproxydata = FeedAsFeedProxyStubData() 
        update = [{"idea_id":111, "bid":4200, "ad_type":188, "media_category":11, "media_name":"baidu"},
                  {"idea_id":222, "bid":2, "ad_type":188, "media_category":11, "media_name":"baidu"},
                  {"idea_id":333, "bid":2, "ad_type":188, "media_category":11, "media_name":"baidu"}]
        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)
        
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "feedproxy is go on"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "bes media group list push bes_media_group:[11]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "app_trade1 before bes_media_group_mapping: [1001]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "app_trade1 after bes_media_group_mapping: [11]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "media_info ttp[2] app_trade1[11] app_trade2[1002] site_trade[1003] media_url[https://www.baidu.com]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "get media_cate[11] media_name[baidu]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # 测试 0 映射为 13
        confdict = {
            "adx_req_trans":"{\"id\":\"123\",\"adslot\":[ \
                    {\"adinfo\":{\"context\":{\"mediumGroup\":0, \"sceneGroup\":1111}}}, \
                    {\"adinfo\":{\"context\":{\"mediumGroup\":22, \"sceneGroup\":2222}}}, \
                    {\"adinfo\":{\"context\":{\"mediumGroup\":33, \"sceneGroup\":3333}}} \
            ]}",
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.restart()
        self.t.tester.sendReq()
 
        exp_str = "bes media group list push bes_media_group:[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "app_trade1 before bes_media_group_mapping: [1001]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "app_trade1 after bes_media_group_mapping: [13]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "media_info ttp[2] app_trade1[13] app_trade2[1002] site_trade[1003] media_url[https://www.baidu.com]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


