#!/usr/bin/env python
# -*- coding:gbk -*-
# bes_media_max_cpm_dict
"""
@author:wuliang09
@copyright:Baidu Inc
@date:
@Desc: bes_media_max_cpm_dict
@ChangeLog:
"""
from lib.feedasmodule.feedas_common import CommonDictFile
import sys
class BesMediaMaxCpmDict(CommonDictFile):
    """bes_media_max_cpm_dict""" 
    def __init__(self):
        col_name_list = ["appsid", "tu", "max_adcpm"]
        self.file_init_string = ""
        super(BesMediaMaxCpmDict, self).__init__(col_name_list)
        self.data_dict_base = {"appsid":"1111111", "tu":"1111111", "max_adcpm":100}
        self.file_path = "./data/bes_media_max_cpm_dict.txt"

class BesTuUserRoiqAdcpmDict(CommonDictFile):
    """bes_tu_user_roiq_adcpm_dict"""
    def __init__(self):
        col_name_list = ["cmatch", "app_sid", "tu", "adv_id", "trans_type", "roiq_adcpm_info"]
        self.file_init_string = ""
        super(BesTuUserRoiqAdcpmDict, self).__init__(col_name_list)
        self.file_path = "./data/bes_tu_user_roiq_adcpm_dict.txt"
