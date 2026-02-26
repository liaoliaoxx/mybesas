#!/usr/bin/env python
# -*- coding: utf-8 -*-
########################################################################
# 
# Copyright (c) 2018 Baidu.com, Inc. All Rights Reserved
# 
########################################################################
 
"""
File: cts/case/TestEncourageVideoVungle.py
Author: hengleike(hengleike@baidu.com)
Date: 2019/02/20
"""
from lib.feedasmodule.feedas_import import FeedAsCase
from lib.feedasmodule.feedas_import import FeedAsFeedProxyStubData
from lib.feedasmodule.feedas_import import AssertTrue
import time

class TestEncourageVideoVungle(FeedAsCase):
    """
    testEncourageVideoVungle
    """

    OWNER = "hengleike"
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
                    '{"key":"app_sid","value":"1408_appsid"}]}]}'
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

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 72)
        self.t.feedas.ModifyConfByCfmod("src_info",
                "src_infos[src_id=1408].product_type",
                "5")
        self.t.feedas.ModifyConfByCfmod("src_info",
                "src_infos[src_id=1408].gid",
                "72")

    def testBsReturnFields(self):
        """testBsReturnFields"""

        # 第一部分：装载数据
        # 1.feedproxy装载数据
        feedproxydata = FeedAsFeedProxyStubData()
        update = []
        update.append({"idea_id": 444, "bid": 4200, "mt_id": 16518, "general_trans_info": {
             "video_file_size":10000, "video_duration":16},
            "ad_type": 188})

        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)
        
        # 第二部分：修改相关开关
        # 1.这个开关需要打开，因为这个涉及在feedproxy环节的赋值
        self.t.feedas.ModifyConfByCfmod("switches",
			"DYNC_set_reward_video_filesize_duration_into_asplog", "1")

        # 2.本次需求的开关
        self.t.feedas.ModifyConfByCfmod("switches",
            "DYNC_return_reward_video_vungle_fields", "1")
        
        # 3.常规开关
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_feedproxy_switch", "1")
        self.t.feedas.InsertConfByCfmod("global_params", "encourage_video_style_srcids", 1408)
        self.t.feedas.InsertConfByCfmod("global_params", "video_lp_no_replace_srcids", 1408)

        # 第三部分：启动as,发送请求
        self.t.feedas.restart()
        self.t.tester.sendReq()
       
        # 第四部分：进行断言的验证
        # 1.验证feedproxy环节接收到了feedbs传递过来的数据
        exp_str = "feedproxy reward video filesize:[10000] duration:[16]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # 2.验证post_process环节往json_dict中赋值的相关三个字段
        exp_str = "post_process video_file_size[10000],video_bitrate[520],video_encoding[h.262]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testBsNotReturnFields(self):
        """testBsNotReturnFields"""

        # 第一部分：装载数据
        # 1.feedproxy装载数据
        feedproxydata = FeedAsFeedProxyStubData()
        update = []

        # 2,在这个case中，bs没有返回video_file_size 和 video_duration字段
        update.append({"idea_id": 444, "bid": 4200, "mt_id": 16518, "general_trans_info": {},
            "ad_type": 188})

        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)
        
        # 第二部分：修改相关开关
        # 1.这个开关需要打开，因为这个涉及在feedproxy环节的赋值
        self.t.feedas.ModifyConfByCfmod("switches",
			"DYNC_set_reward_video_filesize_duration_into_asplog", "1")

        # 2.本次需求的开关
        self.t.feedas.ModifyConfByCfmod("switches",
            "DYNC_return_reward_video_vungle_fields", "1")
        
        # 3.常规开关
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_feedproxy_switch", "1")
        self.t.feedas.InsertConfByCfmod("global_params", "encourage_video_style_srcids", 1408)
        self.t.feedas.InsertConfByCfmod("global_params", "video_lp_no_replace_srcids", 1408)

        # 第三部分：启动as,发送请求
        self.t.feedas.restart()
        self.t.tester.sendReq()
       
        # 第四部分：进行断言的验证
        # 1.验证feedproxy环节接收到了feedbs传递过来的数据，两个数值因为没赋值，都是0
        exp_str = "feedproxy reward video filesize:[0] duration:[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # 2.验证post_process环节往json_dict中赋值的相关三个字段，三个数值因为两个是固定值，其他一个是0
        exp_str = "post_process video_file_size[0],video_bitrate[520],video_encoding[h.262]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


