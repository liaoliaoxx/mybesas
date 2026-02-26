#!/usr/bin/env python
# -*- coding:gbk -*-
#wise top query cpm

"""
@author:songming03
@copyright:Baidu Inc
@date:2017-02-22
@Desc: exp wap query cpm trade dict 
"""
from lib.feedasmodule.feedas_common import CommonDictFile
import sys

class exp_wap_query_cpm_trade_dict(CommonDictFile):
    """exp wap query cpm trade dict"""
    def __init__(self):
        col_name_list =["query", "cpm", "trade"]
        self.file_init_string = ""
        super(exp_wap_query_cpm_trade_dict, self).__init__(col_name_list)
        self.data_dict_base = {"query":"query", "cpm":100, "trade":1}
        self.file_path = "./data/exp_wap_query_cpm_trade_dict.txt"

