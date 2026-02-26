#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: yangweicheng
@copyright: Baidu Inc
@date: 2024-08-23
"""

from lib.requestlib.base_request import *

class Request1251(BaseRequest):
    """
    Defalut request of 1251
    """
    def __init__(self):
        self.reset()

    def reset(self):
        """
        reset all params as init
        """
        BaseRequest.reset(self)
        self.setParam("src_id_0", 1251)
        self.setParam("req_num_0", 2)
        self.setParam("trochi_index", 1251)
        self.setParam("general_trans_data", '{'
                '"data_type":"feedas",'
                '"trans_info_list":['
                    '{"key":"dc_cuid","value":"cuid_123"},'
                    '{"key":"dc_req_pkg","value":"kuaishou.com"},'
                    '{"key":"os_id","value":"2"},'
                    '{"key":"wosid","value":"2"},'
                    '{"key":"device_id","value":"imei_123"},'
                    '{"key":"imei_md5","value":"imei_md5_123"},'
                    '{"key":"oaid_v","value":"oaid_123"},'
                    '{"key":"forum_id","value":"3243258759843"},'
                    '{"key":"forum_name","value":"test1"},'
                    '{"key":"forum_dir","value":"test2"},'
                    '{"key":"forum_second_dir","value":"test21"},'
                    '{"key":"page_name", "value":"FRS"},'
                    '{"key":"thread_title","value":"test4"},'
                    '{"key":"forum_idfa","value":"test5"},'
                    '{"key":"passport_user_id_ums","value":"987654321"},'
                    '{"key":"dev_tp","value":"test_bes_brand"},'
                    '{"key":"tu", "value":"test_tu"},'
                    '{"key":"app_sid", "value":"test_appsid"},'
                    '{"key":"fenrun_1288","value_list":['
                        '{"key":"wi", "value":"1251_wi"},'
                        '{"key":"fn", "value":"1251_fn"},'
                        '{"key":"ctk", "value":"1251_ctk"},'
                        '{"key":"tu", "value":"6141075"},'
                        '{"key":"tm", "value":"1251_tm"},'
                        '{"key":"acid", "value":"1251_acid"},'
                        '{"key":"sdk_v", "value":"1251_sdkv"},'
                        '{"key":"ssp", "value":"1251_ssp"},'
                        '{"key":"td", "value":"1251_td"},'
                        '{"key":"ch", "value":"1251_ch"},'
                        '{"key":"nttp", "value":"1251_nttp"},'
                        '{"key":"app_sid", "value":"1251_appsid"}'
                        ']},'
                    '{"key":"mt_group","value":"['
                        '{\'mt\':\'16515\',\'size_group\':[{\'height\':\'1920\',\'width\':\'1080\'}]},'
                        '{\'mt\':\'3176\',\'size_group\':[{\'height\':\'1920\',\'width\':\'1080\'}]},'
                        '{\'mt\':\'16513\',\'size_group\':[{\'height\':\'1920\',\'width\':\'1080\'}]}'
                        ']"}'
                ']}')

