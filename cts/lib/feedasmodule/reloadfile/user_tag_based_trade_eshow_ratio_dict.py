#!/usr/bin/env python
# -*- coding:gbk -*-
# user_tag_based_eshow_ratio_dict

"""
@author:mashengjie01
@copyright:Baidu Inc
@date:
@Desc: user_tag_based_trade_eshow_ratio_dict
@ChangeLog:
"""

from lib.feedasmodule.feedas_common import CommonDictFile
import sys

class UserTagBasedTradeEshowRatioDict(CommonDictFile):
    """user_tag_based_trade_eshow_ratio_dict""" 
    def __init__(self):
        col_name_list = ["user_tag", "ratio"]
        self.file_init_string = ""
        super(UserTagBasedTradeEshowRatioDict, self).__init__(col_name_list)
        self.data_dict_base = {"user_tag":"1", "ratio":"0.1"}
        self.file_path = "./data/user_tag_based_trade_eshow_ratio_dict.txt"
