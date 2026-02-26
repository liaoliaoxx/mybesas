#!/usr/bin/env python
# -*- coding:gbk -*-
"""
@author:yanggang09
@copyright:Baidu Inc
@date: 
@Desc: bes_conv_profile_dict
@ChangeLog:
"""
from lib.feedasmodule.feedas_common import CommonDictFile
import sys
class BesConvProfileDict(CommonDictFile):
    """bes conv profile dict"""
    def __init__(self):
        col_name_list =["key_type", "key", "value"]
        self.file_init_string = ""
        super(BesConvProfileDict, self).__init__(col_name_list)
        self.data_dict_base = {"key_type": 9, "key": 'Car_maintenance_2', "value": 183}
        self.col_count = 3
        self.file_path = "./data/bes_conv_profile_dict.txt"
