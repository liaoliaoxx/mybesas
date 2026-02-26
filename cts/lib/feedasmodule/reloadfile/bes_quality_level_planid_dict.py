#!/usr/bin/env python
# -*- coding:gbk -*-

"""
@author:liuqi19
@copyright:Baidu Inc
@date:
@Desc: bes_quality_level_planid_dict
@ChangeLog:
"""

from lib.feedasmodule.feedas_common import CommonDictFile
import sys

class BesQualityLevelPlanidDict(CommonDictFile):
    """ bes quality_level plan_id dict""" 
    def __init__(self):
        col_name_list = ["plan_id"]
        self.file_init_string = ""
        super(BesQualityLevelPlanidDict, self).__init__(col_name_list)
        self.data_dict_base = {"plan_id":"0000000"}
        self.file_path = "./data/bes_quality_level_planid_dict.txt"
