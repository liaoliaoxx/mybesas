#!/usr/bin/env python
# -*- coding:gbk -*-
# tu_whitelist

"""
@author:liuqi19
@copyright:Baidu Inc
@date:
@Desc: tu_bes_level_dict
@ChangeLog:
"""

from lib.feedasmodule.feedas_common import CommonDictFile
import sys

class TuPamixerFilterDict(CommonDictFile):
    """tu bes level""" 
    def __init__(self):
        col_name_list = ["tu"]
        self.file_init_string = ""
        super(TuPamixerFilterDict, self).__init__(col_name_list)
        self.data_dict_base = {"tu":"0000000"}
        self.file_path = "./data/tu_pamixer_filter_dict.txt"
