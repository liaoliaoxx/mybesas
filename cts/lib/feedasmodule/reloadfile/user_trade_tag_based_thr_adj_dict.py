#!/usr/bin/env python
# -*- coding:gbk -*-
# user_trade_tag_based_thr_adj_dict

"""
@author:mashengjie01
@copyright:Baidu Inc
@date:
@Desc: user_trade_tag_based_thr_adj_dict
@ChangeLog:
"""

from lib.feedasmodule.feedas_common import CommonDictFile
import sys

class UserTradeTagBasedTradeThrAdjDict(CommonDictFile):
    """user_trade_tag_based_thr_adj_dict""" 
    def __init__(self):
        col_name_list = ["tag", "ctr_ratio", "cpm_ratio"]
        self.file_init_string = ""
        super(UserTradeTagBasedTradeThrAdjDict, self).__init__(col_name_list)
        self.data_dict_base = {"tag":"1", "ctr_ratio":"1.0", "cpm_ratio":"1.0"}
        self.file_path = "./data/user_trade_tag_based_thr_adj_ratio_dict.txt"
