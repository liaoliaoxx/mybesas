#!/usr/bin/env python
# -*- coding:gbk -*-
#ocpc_api_dict

"""
@author:yangziqiang
@copyright:Baidu Inc
@date:
@Desc: ocpc_api_dict
@ChangeLog:
"""
from lib.feedasmodule.feedas_common import CommonDictFile
import sys

class ocpc_api_dict(CommonDictFile):
    """ocpc_api_dict"""
    def __init__(self):
        col_name_list =["unit_id"]
        self.file_init_string = ""
        super(ocpc_api_dict, self).__init__(col_name_list)
        self.data_dict_base = {"unit_id":123}
        self.file_path = "./data/ocpc_api_dict.txt"

