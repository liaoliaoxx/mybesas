#!/usr/bin/env python
# -*- coding:gbk -*-
#duxiaodian_whitelist_dict
"""
@author:dengyuting
@copyright:Baidu Inc
@date: 2021-06-22
@Desc: duxiaodian_whitelist_dict
@ChangeLog:
"""
from lib.feedasmodule.feedas_common import CommonDictFile
import sys
class DuxiaodianWhitelistDict(CommonDictFile):
    """DuxiaodianWhitelistDict"""
    def __init__(self):
        col_name_list =["user_id"]
        self.file_init_string = ""
        super(DuxiaodianWhitelistDict, self).__init__(col_name_list)
        self.data_dict_base = {"userid": 123}
        self.file_path = "./data/duxiaodian_whitelist_dict.txt"
