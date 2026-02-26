# -*- coding:gbk -*-
# device_brand_format_dict
"""
@author:liqinglong
@copyright:Baidu Inc
@date:
@Desc: zhitou_device_url_dict
@ChangeLog:
"""
from lib.feedasmodule.feedas_common import CommonDictFile
import sys
class ZhitouDeviceUrlDict(CommonDictFile):
    """ZhitouDeviceUrlDict""" 
    def __init__(self):
        col_name_list = ["device_brand", "url_prefix"]
        self.file_init_string = ""
        super(ZhitouDeviceUrlDict, self).__init__(col_name_list)
        self.data_dict_base = {"device_brand":"HUAWEI", "url_prefix":"appmarket://details?id="}
        self.file_path = "./data/zhitou_device_url_dict.txt"
