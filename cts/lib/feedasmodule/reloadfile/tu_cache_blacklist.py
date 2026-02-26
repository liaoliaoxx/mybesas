#!/usr/bin/env python
# -*- coding:gbk -*-
#src_

"""
@author:batu
@copyright:Baidu Inc
@date:
@Desc: src_tu_cache_blacklist
@ChangeLog:
"""

from lib.feedasmodule.feedas_common import CommonDictFile
import sys

class tu_cache_blacklist(CommonDictFile):
    """tu_cache_blacklist""" 
    def __init__(self):
        col_name_list = ["tu"]
        self.file_init_string = ""
        super(tu_cache_blacklist, self).__init__(col_name_list)
        self.data_dict_base = {"tu":"1234567"}
        self.file_path = "./data/tu_cache_blacklist.txt"
