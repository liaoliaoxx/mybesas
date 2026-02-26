#!/usr/bin/env python
# -*- coding: utf-8 -*-
########################################################################
# 
# Copyright (c) 2018 Baidu.com, Inc. All Rights Reserved
# 
########################################################################
 
"""
File: cts/case/TestEncourageVideoInfo.py
Author: xiejun02(xiejun02@baidu.com)
Date: 2018/11/02 17:44:15
"""
from lib.feedasmodule.feedas_import import *
import time
class TestEncourageVideoInfo(FeedAsCase):
    """
    testEncourageVideoInfo
    """

    OWNER = "xiejun02"
    RESTART = False
    quick = []
    slow = []
    daily = []
    ignorelist = ["ALL"] # TODO: need fix

    def setUp(self):
        """公用配置等写在这里"""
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
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_component_mt", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_feedproxy_switch", "1")

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 72)
        self.t.feedas.ModifyConfByCfmod("src_info",
                "src_infos[src_id=1408].product_type",
                "5")
        self.t.feedas.ModifyConfByCfmod("src_info",
                "src_infos[src_id=1408].gid",
                "72")
    
    def testEncourageVideoInfo(self):
        """testEncourageVideInfo"""
        feedproxydata = FeedAsFeedProxyStubData()
        update = []
        update.append({"idea_id": 444, "bid": 4200, "mt_id": 16518, "general_trans_info": {
             "video_height":1, "video_width":2, "video_poster_height":3, "video_poster_width":4},
            "ad_type": 188})

        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_feedproxy_switch", "1")

        self.t.feedas.restart()
        self.t.tester.sendReq()
       
        exp_str = "video_height[1], video_width[2], video_poster_height[3],video_poster_width[4]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
    
        update = []
        update.append({"idea_id": 444, "bid": 4200, "mt_id": 16518, "general_trans_info": {},
            "ad_type": 188})
        
        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)

        self.t.feedas.restart()
        self.t.tester.sendReq()
        
        exp_str = "video_height[0], video_width[0], video_poster_height[0],video_poster_width[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        update= []
        update.append({"idea_id": 444, "bid": 4200, "mt_id": 16525, "general_trans_info": {
            "video_height":5, "video_width":6, "video_poster_height":7, "video_poster_width":8},
            "ad_type": 188})

        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)
        self.t.feedas.restart()
        self.t.tester.sendReq()
       
        exp_str = "video_height[5], video_width[6], video_poster_height[7],video_poster_width[8]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testEncourageVideoFileSizeDuration(self):
        """testEncourageVideoFileSizeDuration"""

        # 第一次验证：验证文件大小为10000，时长为16
        # 1.feedproxy装载数据
        feedproxydata = FeedAsFeedProxyStubData()
        update = []
        update.append({"idea_id": 444, "bid": 4200, "mt_id": 16518, "general_trans_info": {
             "video_file_size":10000, "video_duration":16},
            "ad_type": 188})

        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)
        self.t.feedas.ModifyConfByCfmod("switches",
			"DYNC_set_reward_video_filesize_duration_into_asplog", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_feedproxy_switch", "1")
        self.t.feedas.InsertConfByCfmod("global_params", "encourage_video_style_srcids", 1408)
      
        self.t.feedas.restart()
        self.t.tester.sendReq()
       
        # 2.进行断言的验证
        exp_str = "feedproxy reward video filesize:[10000] duration:[16]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "set_reward_video_file_size:[10000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "set_reward_video_duration:[16]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # 第二次验证：验证文件大小和时长大小，feedproxy没有传递
        # 1.feedproxy装载数据
        update = []
        update.append({"idea_id": 444, "bid": 4200, "mt_id": 16518, "general_trans_info": {},
            "ad_type": 188})
        
        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)
        self.t.feedas.restart()
        self.t.tester.sendReq()
        
        # 2.进行断言的验证
        exp_str = "feedproxy reward video filesize:[0] duration:[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "set_reward_video_file_size:[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "set_reward_video_duration:[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

