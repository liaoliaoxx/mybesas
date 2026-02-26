#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: youtao
@copyright: Baidu Inc
@date: 2018.10.26
"""
from lib.feedasmodule.feedas_import import *
import time

class TestBesNoticeAddFieldsCase(FeedAsCase):
    """
    add some fields to notice log
    """

    OWNER = "youtao"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """公用配置等可在这里写"""
         
        general_trans_data = '{"data_type":"feedas", "trans_info_list":[' \
                '{"key":"refresh_state","value":"2"},' \
                '{"key":"refresh_count","value":"5"},' \
                '{"key":"min_cpm", "value":"5100"},' \
                '{"key":"sdk_v","value":"feedas_sdkv"},' \
                '{"key":"fenrun_1288","value_list":[' \
                    '{"key":"sdk_v","value":"1288_sdkv"}' \
                    ']},' \
		'{"key":"fc_mt_whitelist","value_list":[' \
	            '{"key":"mt_whitelist_id_1","value":"3177"},' \
		    '{"key":"mt_whitelist_id_2", "value":"16515"},' \
		    '{"key":"mt_whitelist_id_3", "value":"3176"}' \
                    ']},' \
                '{"key":"min_cpm", "value":"5100"},' \
                '{"key":"bes_pic_width", "value":"640"},' \
                '{"key":"bes_pic_height", "value":"270"}' \
            ']}'

        confdict = {
            "src_num":1,
            "src_id_0":1288,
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

        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288]." \
                                        "product_type", "5")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "src_id_conf[1].src_id", \
                                        1288)

    def testBesNoticeCommonFieldsSwitch(self):
        """test DYNC_bes_notice_common_fields"""

        confdict = {
                    "DYNC_bs_req_add_tu_appsid":"1",
                    "DYNC_bes_req_pic_size":"1"}
                    #"DYNC_bes_notice_common_fields":"1"}
        self.t.feedas.setConfsValue("switches", **confdict)

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id":51, "ad_lib_src":4},
                  {"user_id":52, "ad_lib_src":4},
                  {"user_id":53, "ad_lib_src":4},
                  {"user_id":54, "ad_lib_src":4}]

        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        #test switch open
        exp_str = "notice log set min_cpm[5100]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "notice log set bes_pic_width[640] bes_pic_height[270]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "notice log set sdk_v[feedas_sdkv]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "bes add common field to notice log"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        #exp_str = "set ad_lib_src key in notice_log_adv_field_map"
        #AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        #exp_str = "notice log add field ad_lib_src[4]"
        #AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        #exp_str = "add ad_lib_src value to adv_log_field success"
        #AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testBesNoticeMtWhitelistSwitch(self):
        """test DYNC_bes_notice_mt_whitelist"""
        
        confdict = {
                    "DYNC_bs_req_add_tu_appsid":"1"}
                    #"DYNC_bes_notice_mt_whitelist":"1"}
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        #test switch open
        exp_str = "notice log set mt_whitelist[3177]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "notice log set mt_whitelist[16515]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "notice log set mt_whitelist[3176]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "bes add mt_whitelist field to notice log"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
    
