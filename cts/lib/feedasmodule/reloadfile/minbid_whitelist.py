#!/usr/bin/env python
# -*- coding:gbk -*-
#src_

"""
@author:batu
@copyright:Baidu Inc
@date:
@Desc: minbid_whitelist
@ChangeLog:
"""

from lib.feedasmodule.feedas_common import CommonDictFile
import sys

class minbid_whitelist(CommonDictFile):
    """minbid_whitelist""" 
    def __init__(self):
        col_name_list = ["ideaid"]
        self.file_init_string = ""
        super(minbid_whitelist, self).__init__(col_name_list)
        self.data_dict_base = {"ideaid":"11111"}
        self.file_path = "./data/minbid_whitelist.txt"
