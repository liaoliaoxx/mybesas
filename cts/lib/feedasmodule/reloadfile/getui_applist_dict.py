#!/usr/bin/env python
# -*- coding:gbk -*-
#coec_unitid_cvr_dict
"""
@author:xiayulu
@copyright:Baidu Inc
@date:
@Desc: getui_applist_dict
@ChangeLog:
"""
from lib.feedasmodule.feedas_common import CommonDictFile
import sys
class GetuiApplistDict(CommonDictFile):
    """getui_applist_dict"""
    def __init__(self):
        col_name_list = ["appid", "id"]
        self.file_init_string = ""
        super(GetuiApplistDict, self).__init__(col_name_list)
        self.data_dict_base = {"appid": 34654478, "id": 1}
        self.file_path = "./data/getui_applist_dict.txt"
