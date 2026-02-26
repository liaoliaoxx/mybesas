#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: yangweicheng
@copyright: Baidu Inc
@date: 2024-08-23
"""

from lib.requestlib.base_request import *

class Request1249(BaseRequest):
    """
    Defalut request of 1249
    """
    def __init__(self):
        self.reset()

    def reset(self):
        """
        reset all params as init
        """
        BaseRequest.reset(self)
        self.setParam("src_id_0", 1249)
        self.setParam("req_num_0", 3)
        self.setParam("general_trans_data", '{'
                '"data_type":"feedas",'
                '"trans_info_list":['
                    '{"key":"refresh_state","value":"2"},'
                    '{"key":"refresh_count","value":"5"},'
                    '{"key":"device_id","value":"idfa_test_123" },'
                    '{"key":"app_sid","value":"c757fe0a"},'
                    '{"key":"min_cpm","value":"5100"},'
                    '{"key":"fc_mt_whitelist_new","value_list":['
                        '{"key":"mt_id_1","value":"3177"},'
                        '{"key":"mt_id_2","value":"3177"}'
                    ']},'
                    '{"key":"fenrun_1251","value_list":['
                        '{"key":"wi","value":"1251_wi"},'
                        '{"key":"fn","value":"1251_fn"},'
                        '{"key":"ctk","value":"1251_ctk"},'
                        '{"key":"tu","value":"6141075"},'
                        '{"key":"tm","value":"1251_tm"},'
                        '{"key":"acid","value":"1251_acid"},'
                        '{"key":"sdk_v","value":"1251_sdkv"},'
                        '{"key":"ssp","value":"1251_ssp"},'
                        '{"key":"td","value":"1251_td"},'
                        '{"key":"ch","value":"1251_ch"},'
                        '{"key":"nttp","value":"1251_nttp"},'
                        '{"key":"app_sid","value":"1251_appsid"}'
                    ']},'
                    '{"key":"tu", "value":"oppo1021217178"},'
                    '{"key":"forum_id","value":"3243258759843"},'
                    '{"key":"forum_name","value":"test1"},'
                    '{"key":"forum_dir","value":"test2"},'
                    '{"key":"forum_second_dir","value":"test21"},'
                    '{"key":"page_name", "value":"FRS"},'
                    '{"key":"thread_title","value":"test4"},'
                    '{"key":"forum_idfa","value":"test5"},'
                    '{"key":"app_trade1","value":"121"},'
                    '{"key":"app_trade2","value":"122"},'
                    '{"key":"site_trade","value":"science"},'
                    '{"key":"kaiwu_sdk_version","value":"sb_feeds_flow"},'
                    '{"key":"nttp","value":"test_nttp"},'
                    '{"key":"dev_tp","value":"bes_brand"}'
                ']}')
