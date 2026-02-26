#!/usr/bin/env python
# -*- coding:gbk -*-
#wise top query cpm

"""
@author:songyunjiao
@copyright:Baidu Inc
@date:
@Desc: top query 
@ChangeLog:
"""
from lib.feedasmodule.feedas_common import CommonDictFile
import sys

class top_query_dict(CommonDictFile):
    """top query dict"""
    def __init__(self):
        col_name_list =["query"]
        self.file_init_string = ""
        super(top_query_dict, self).__init__(col_name_list)
        self.data_dict_base = {"query":""}
        self.file_path = "./data/query_dict.txt"
