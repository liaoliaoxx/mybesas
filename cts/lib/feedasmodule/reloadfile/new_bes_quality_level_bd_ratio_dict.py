#!/usr/bin/env python
# -*- coding:gbk -*-

"""
@author:liuqi19
@copyright:Baidu Inc
@date:
@Desc: new_bes_quality_level_bd_ratio_dict
@ChangeLog:
"""

from lib.feedasmodule.feedas_common import CommonDictFile
import sys

class NewBesQualityLevelBdRatioDict(CommonDictFile):
    """new bes quality_level budget_control ratio dict""" 
    def __init__(self):
        col_name_list = ["budget_id", "plan_id", "ratio"]
        self.file_init_string = ""
        super(NewBesQualityLevelBdRatioDict, self).__init__(col_name_list)
        self.data_dict_base = {"budget_id":"0000000", "plan_id":"00000", "ratio":"0"}
        self.file_path = "./data/new_bes_quality_level_bd_ratio_dict.txt"
