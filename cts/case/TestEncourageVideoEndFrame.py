#!/usr/bin/env python
# -*- coding:utf-8 -*-
"""
@author: zhijun(zhijun@baidu.com)
@copyright:Baidu Inc
@date: 2020/05/26
"""
from lib.feedasmodule.feedas_import import *

class TestEncourageVideoEndFrame(FeedAsCase):
    """
    TestEncourageVideoEndFrame
    """
    OWNER = "zhijun"
    RESTART = False
    quick = []
    slow = []
    daily = []
    ignorelist = ["ALL"] # TODO: need fix

    def setUp(self):
        """公用配置等写在这里"""

        #构造请求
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

        # 修改配置
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_component_mt", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_feedproxy_switch", "1")

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 72)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1408].product_type", "5")
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1408].gid", "72")

    def testEncourageVideoEndFrame1(self):

        """testEncourageVideoEndFrame"""

        # 修改配置
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_encourage_video_end_frame", "1")
        self.t.feedas.ModifyConfByCfmod("global_params", "end_frame_srcids", "1408")

        # 修改词表 UnitEndFrameDict
        unit_end_frame_dict = UnitEndFrameDict()
        unit_end_frame_dict.append(**{"plan_id": 126953389, "unit_id": 4785687733, 
                    "end_frame": "https://www.baidu.com?test=1"})
        unit_end_frame_dict.append(**{"plan_id": 123987654, "unit_id": 0, 
                    "end_frame": "https://www.baidu.com?test=2"})
        self.t.feedas.setReloadFile(UnitEndFrameDict, unit_end_frame_dict)

        # feedproxy的桩数据，unit_id命中词表
        feedproxydata = FeedAsFeedProxyStubData()
        update = []
        update.append({"user_id": 1234, "plan_id": 126953389, "unit_id": 4785687733, "idea_id": 123, 
                        "bid": 4500, "mt_id": 16518, "ad_type": 188})
        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)
        # 启动feedas，发送第一条请求
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "hit unit_end_frame_dict by unit_id, plan_id[126953389] unit_id[4785687733], " \
                    "get end_frame_url[https://www.baidu.com?test=1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = 'end_frame: "https://www.baidu.com?test=1"'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
    
        # feedproxy的桩数据，plan_id命中词表
        feedproxydata = FeedAsFeedProxyStubData()
        update = []
        update.append({"user_id": 1235, "plan_id": 123987654, "unit_id": 1234567890, "idea_id": 345, 
                        "bid": 4200, "mt_id": 16518, "ad_type": 188})
        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)
        # 启动feedas，发送第二条请求
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "hit unit_end_frame_dict by plan_id, plan_id[123987654] unit_id[1234567890], "\
                    "get end_frame_url[https://www.baidu.com?test=2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = 'end_frame: "https://www.baidu.com?test=2"'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # feedproxy的桩数据，unit_id、plan_id都没命中词表
        feedproxydata = FeedAsFeedProxyStubData()
        update = []
        update.append({"user_id": 1236, "plan_id": 998765432, "unit_id": 2345678901, "idea_id": 567, 
                        "bid": 4200, "mt_id": 16518, "ad_type": 188})
        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)
        # 启动feedas，发送第三条请求
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "hit unit_end_frame_dict by plan_id, plan_id[998765432] unit_id[2345678901]"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
