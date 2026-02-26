#!/usr/bin/env python
# -*- coding:gbk -*-
# huichuan_level_dict

"""
@author:liuqi19
@copyright:Baidu Inc
@date:
@Desc: huichuan_level_dict
@ChangeLog:
"""

from lib.feedasmodule.feedas_common import CommonDictFile
import sys

class HuichuanLevelDict(CommonDictFile):
    """huichuan level""" 
    def __init__(self):
        col_name_list = ["tu", "flow_level"]
        self.file_init_string = ""
        super(HuichuanLevelDict, self).__init__(col_name_list)
        self.data_dict_base = {"tu":"0000000", "flow_level":"100"}
        self.file_path = "./data/huichuan_level_dict.txt"
