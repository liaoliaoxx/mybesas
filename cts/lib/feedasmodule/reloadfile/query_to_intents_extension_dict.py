#!/usr/bin/env python
# -*- coding:gbk -*-
#query to intents dict

"""
@author:luobangliu
@copyright:Baidu Inc
@date:2017/09/13
@query to intents dict
@ChangeLog:
"""
from lib.feedasmodule.feedas_common import CommonDictFile
import sys

class QueryToIntentsExtensionDict(CommonDictFile):
    """query_to_intents_dict"""
    def __init__(self):
        col_name_list =["query","intents"]
        self.file_init_string = ""
        super(QueryToIntentsExtensionDict, self).__init__(col_name_list)
        self.data_dict_base = {"query": "123", "intents": "123"}
        self.file_path = "./data/query_to_intents_extension_dict.txt"

