#!/usr/bin/env python
# -*- coding:gbk -*-
# cuid_level_adv_tag_based_thr_adj_dict
"""
@author:mashengjie01
@copyright:Baidu Inc
@date:
@Desc: cuid_level_adv_tag_based_thr_adj_dict
@ChangeLog:
"""

from lib.feedasmodule.feedas_common import CommonDictFile
import sys

class CuidLevelAdvTagBasedThrAdjDict(CommonDictFile):
    """cuid_level_adv_tag_based_thr_adj_dict""" 
    def __init__(self):
        col_name_list = ["tag", "level", "ctr_ratio", "cpm_ratio"]
        self.file_init_string = ""
        super(CuidLevelAdvTagBasedThrAdjDict, self).__init__(col_name_list)
        self.data_dict_base = {"tag":"1", "level":"1", "ctr_ratio":"1.0", "cpm_ratio":"1.0"}
        self.file_path = "./data/cuid_level_adv_tag_based_thr_adj_dict.txt"
