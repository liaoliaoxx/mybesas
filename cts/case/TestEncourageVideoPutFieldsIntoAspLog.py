#!/usr/bin/env python
# -*- coding: utf-8 -*-
########################################################################
# 
# Copyright (c) 2018 Baidu.com, Inc. All Rights Reserved
# 
########################################################################
 
"""
File: cts/case/TestEncourageVideoInfo.py
Author: hengleike(hengleike@baidu.com)
Date: 2018/12/13 17:44:15
"""
from lib.feedasmodule.feedas_import import FeedAsFeedProxyStubData
from lib.feedasmodule.feedas_import import FeedAsCase
from lib.feedasmodule.feedas_import import AssertTrue
import time


class TestEncourageVideoPutFieldsIntoAspLog(FeedAsCase):
    """
    TestEncourageVideoPutFieldsIntoAspLog
    """

    OWNER = "hengleike"
    RESTART = False
    quick = []
    slow = []
    daily = []
    ignorelist = ["ALL"] # TODO: need fix

    def setUp(self):
        """公用配置等写在这里"""

        # 第一部分：构造请求
        # 1. 构造1408上的 general_trans_data
        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"refresh_count","value":"5"},' \
                '{"key":"app_sid", "value":"test_appsid"},' \
                '{"key":"tu", "value":"test_tu"}, {"key": "fenrun_1408", "value_list":[' \
                    '{"key":"wi","value":"1408_wi"},' \
                    '{"key":"fn","value":"1408_fn"},' \
                    '{"key":"ctk","value":"1408_ctk"},' \
                    '{"key":"tu","value":"1408_tu"},' \
                    '{"key":"adclass", "value":"1408_adclass"},' \
                    '{"key":"tm","value":"1408_tm"},' \
                    '{"key":"acid","value":"1408_acid"},' \
                    '{"key":"sdk_v","value":"1408_sdkv"},' \
                    '{"key":"ssp","value":"1408_ssp"},' \
                    '{"key":"td","value":"1408_td"},' \
                    '{"key":"ch","value":"1408_ch"},' \
                    '{"key":"nttp","value":"1408_nttp"},' \
                    '{"key":"app_sid","value":"1408_appsid"}]},' \
                '{"key":"fc_mt_whitelist_new","value_list":[' \
                '{"key":"mt_id_1", "value":"16518"},' \
                '{"key":"mt_id_2", "value":"16518,16524"}]}]}'


        # 2.把 general_trans_data 赋值到 confdict
        confdict = {
            "src_num":1,
            "src_id_0":1408,
            "req_num_0":1,
            "passport":987654321,
            "refer":"https://xianzhao.refer",
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                    "wnettype:2;ua:hewu_ua_11;" \
                    "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                    "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }

        # 第二部分：装载请求 并修改配置
        # 1.前文中请求发给feedas
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_component_mt", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_feedproxy_switch", "1")

        # 2.修改几个动态开关
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 72)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1408].product_type", "5")
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1408].gid", "72")

    def testEncourageVideoPutFieldsV1(self):

        """testEncourageVideoPutFieldsFeatureLog"""

        # 第一部分：修改feedproxy的桩数据，现在feedas不再直接访问feedbs，所以不再构造feedbs的桩
        feedproxydata = FeedAsFeedProxyStubData()
        update = []
        update.append({"idea_id": 444, "bid": 4200, "mt_id": 16518, "general_trans_info": {
             "video_height":1, "video_width":2, "video_poster_height":3, "video_poster_width":4},
            "ad_type": 188})

        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)

        # 第二部分：修改开关，发送请求
        # 1.修改开关
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_feedproxy_switch", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_set_reward_video_fields_into_asplog", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_encourage_video_style_xinxin_nodiff", "1")

        self.t.feedas.ModifyConfByCfmod("global_params", "video_lp_no_replace_srcids", 1408)
        self.t.feedas.InsertConfByCfmod("global_params", "encourage_video_style_srcids", 1408)
        self.t.feedas.InsertConfByCfmod("global_params", "encourage_video_score_base", 4.5)
        self.t.feedas.InsertConfByCfmod("global_params", "encourage_video_downloads_base", 30000)
        self.t.feedas.InsertConfByCfmod("global_params", "encourage_video_comments_base", 10000)

        # 2.第一次发送请求，验证高度分别是 1 2 3 4
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "video_height[1], video_width[2], video_poster_height[3],video_poster_width[4]"
        
        # 3.第一次发送请求的相关断言
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        AssertTrue(self.t.checker.checkWfLogfromStr("feedproxy encourage_video_style_info"))
        AssertTrue(self.t.checker.checkWfLogfromStr("feedproxy encourage_video_style_info "
		+ "is_src_in_config"))
        AssertTrue(self.t.checker.checkWfLogfromStr("feedproxy encourage_video_style_info end"))
        AssertTrue(self.t.checker.checkWfLogfromStr("response process module " 
		+ "encourage_video_style_info"))
        AssertTrue(self.t.checker.checkWfLogfromStr("set_reward_video_poster_url:[-]"))
        AssertTrue(self.t.checker.checkWfLogfromStr("set_reward_video_poster_csid:[-]"))
        AssertTrue(self.t.checker.checkWfLogfromStr("set_reward_video_poster_layout:[4|3]"))
        AssertTrue(self.t.checker.checkWfLogfromStr("set_reward_video_layout:[2|1]"))
        AssertTrue(self.t.checker.checkWfLogfromStr("set_reward_video_comments:[13250]"))
        AssertTrue(self.t.checker.checkWfLogfromStr("set_reward_video_downloads:[34100]"))
        AssertTrue(self.t.checker.checkWfLogfromStr("set_reward_video_score:[4.500000]"))


        # 3.第二次发送请求，当返回中没有宽和高四个字段的时候，验证0值
        update = []
        update.append({"idea_id": 444, "bid": 4200, "mt_id": 16518, "general_trans_info": {},
            "ad_type": 188})
        
        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "video_height[0], video_width[0], video_poster_height[0],video_poster_width[0]"
        
        # 4.第二次发送请求的相关断言
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str)) 
        AssertTrue(self.t.checker.checkWfLogfromStr("feedproxy encourage_video_style_info"))
        AssertTrue(self.t.checker.checkWfLogfromStr("feedproxy encourage_video_style_info "
		+ "is_src_in_config"))
        AssertTrue(self.t.checker.checkWfLogfromStr("feedproxy encourage_video_style_info end"))
        AssertTrue(self.t.checker.checkWfLogfromStr("response process module "
		+ "encourage_video_style_info"))
        AssertTrue(self.t.checker.checkWfLogfromStr("set_reward_video_poster_url:[-]"))
        AssertTrue(self.t.checker.checkWfLogfromStr("set_reward_video_poster_csid:[-]"))
        AssertTrue(self.t.checker.checkWfLogfromStr("set_reward_video_poster_layout:[0|0]"))
        AssertTrue(self.t.checker.checkWfLogfromStr("set_reward_video_layout:[0|0]"))
        AssertTrue(self.t.checker.checkWfLogfromStr("set_reward_video_comments:[13250]"))
        AssertTrue(self.t.checker.checkWfLogfromStr("set_reward_video_downloads:[34100]"))
        AssertTrue(self.t.checker.checkWfLogfromStr("set_reward_video_score:[4.500000]"))
	
        # 5.第三次发送请求，再次更换四个字段的数值，再次验证数值是不是5 6 7 8
        update= []
        update.append({"idea_id": 444, "bid": 4200, "mt_id": 16525, "general_trans_info": {
            "video_height":5, "video_width":6, "video_poster_height":7, "video_poster_width":8},
            "ad_type": 188})

        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)


        self.t.feedas.restart()
        self.t.tester.sendReq()
       
        # 6.第三次的发送请求的相关断言
        exp_str = "video_height[5], video_width[6], video_poster_height[7],video_poster_width[8]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        AssertTrue(self.t.checker.checkWfLogfromStr("feedproxy encourage_video_style_info"))
        AssertTrue(self.t.checker.checkWfLogfromStr("feedproxy encourage_video_style_info "
		+ "is_src_in_config"))
        AssertTrue(self.t.checker.checkWfLogfromStr("feedproxy encourage_video_style_info end"))
        AssertTrue(self.t.checker.checkWfLogfromStr("response process module "
		+ "encourage_video_style_info"))
        AssertTrue(self.t.checker.checkWfLogfromStr("set_reward_video_poster_url:[-]"))
        AssertTrue(self.t.checker.checkWfLogfromStr("set_reward_video_poster_csid:[-]"))
        AssertTrue(self.t.checker.checkWfLogfromStr("set_reward_video_poster_layout:[4|3]"))
        AssertTrue(self.t.checker.checkWfLogfromStr("set_reward_video_comments:[13250]"))
        AssertTrue(self.t.checker.checkWfLogfromStr("set_reward_video_downloads:[34100]"))
        AssertTrue(self.t.checker.checkWfLogfromStr("set_reward_video_score:[4.500000]"))
