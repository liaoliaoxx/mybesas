#!/usr/bin/env python
# -*- coding:gbk -*-

"""
@author:liuqi19
@copyright:Baidu Inc
@date:
@Desc: bes_quality_level_bd_ratio_dict
@ChangeLog:
"""

from lib.feedasmodule.feedas_common import CommonDictFile
import sys

class BesQualityLevelBdRatioDict(CommonDictFile):
    """ bes quality_level budget_control ratio dict""" 
    def __init__(self):
        col_name_list = ["budget_id", "ratio"]
        self.file_init_string = ""
        super(BesQualityLevelBdRatioDict, self).__init__(col_name_list)
        self.data_dict_base = {"budget_id":"0000000", "ratio":"0"}
        self.file_path = "./data/bes_quality_level_bd_ratio_dict.txt"
