#!/usr/bin/env python
# -*- coding:gbk -*-
# device_brand_format_dict

"""
@author:menjunyi
@copyright:Baidu Inc
@date:
@Desc: device_brand_format_dict
@ChangeLog:
"""

from lib.feedasmodule.feedas_common import CommonDictFile
import sys

class DeviceBrandFormatDict(CommonDictFile):
    """DeviceBrandFormatDict""" 
    def __init__(self):
        col_name_list = ["device_brand", "device_brand_id", "device_price_id"]
        self.file_init_string = ""
        super(DeviceBrandFormatDict, self).__init__(col_name_list)
        self.data_dict_base = {"device_brand": "HWI-AL00", "device_brand_id": "3", "device_price_id": "2"}
        self.file_path = "./data/device_brand_format_dict.txt"
