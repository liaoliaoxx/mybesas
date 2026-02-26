#!/usr/bin/env python
# -*- coding:gbk -*-
#boost_time_pv_ratio_dict
"""
@author:liyueyang
@copyright:Baidu Inc
@date:
@Desc: boost_time_pv_ratio_dict
@ChangeLog:
"""
from lib.feedasmodule.feedas_common import CommonDictFile
import sys
class BoostTimePvRatioDict(CommonDictFile):
    """BoostTimePvRatioDict"""
    def __init__(self):
        col_name_list =["src_id", "curr_minute", "pv_ratio"]
        self.file_init_string = ""
        super(BoostTimePvRatioDict, self).__init__(col_name_list)
        self.data_dict_base = {"src_id": 1092, "curr_minute": 720, "pv_ratio": 0.4}
        self.file_path = "./data/boost_time_pv_ratio_dict.txt"
