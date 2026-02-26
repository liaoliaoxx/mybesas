#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: zhangshiyang02
@copyright: Baidu Inc
@date: 2020.04.25
"""

from lib.feedasmodule.feedas_import import *
import time

class TestPassDeviceidEncryptType(FeedAsCase):
    """
    TestPassDeviceidEncryptType
    """
    OWNER = "zhangshiyang02"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []
    def setUp(self):
        """set up"""
        confdict = {
            "DYNC_component_mt": "1",
            "DYNC_calc_ad_cpm": "1",
            "DYNC_ad_cpm_layer_fix": "1",
            "DYNC_get_pic_size_from_feedbs_res": "1",
            "DYNC_set_as_product_type":"1",
            "DYNC_pass_device_id_encrypt_type":"1",
        }

        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 43)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].gid", 43)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].product_type", "5")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "src_id_conf[1].src_id", 1288)
        self.t.feedas.ModifyConfByCfmod("global_params", "usercenter_srcids", "1288")

        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"beid","value":"111111" },' \
                             '{"key":"device_id_encrypt_type","value":"2"},' \
                             '{"key":"device_id","value":"imei_test_123"},' \
                             '{"key":"android_id","value":"test_android_id"},' \
                             '{"key":"fc_mt_whitelist_new","value_list":[' \
                             '{"key":"mt_id_1", "value":"3177"},' \
                             '{"key":"mt_id_2", "value":"3177"}]}]}'
        confdict = {
                "src_num":1,
                "src_id_0":1288,
                "req_num_0":3,
                "passport":987654321,
                "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
                "general_trans_data":general_trans_data,
                "req_print":"wadptid:555555511118888;"
                            "wuid:wiaui_1309841333_7833;"
                            "wosid:2;wbwsver:IE_explorer;"
                            "wosver:windows;wbwsid:800;"
                            "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2",
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

    def testPassDeviceidEncryptType(self):
        """testPassDeviceidEncryptType"""

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "aspreq_data.device_id_encrypt_type =2 from general_trans_data"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "device_id_encrypt_type = 2, just copy"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "set_device_id_encrypt_type[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
