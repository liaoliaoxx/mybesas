#!/usr/bin/env python
# -*- coding:gbk -*-
#coec_unitid_cvr_dict
"""
@author:wangwenjing05
@copyright:Baidu Inc
@date:
@Desc: getui_applist_category_dict
@ChangeLog:
"""
from lib.feedasmodule.feedas_common import CommonDictFile
import sys
class GetuiApplistCategoryDict(CommonDictFile):
    """getui_applist_category_dict"""
    def __init__(self):
        col_name_list = ["appid", "category"]
        self.file_init_string = ""
        super(GetuiApplistCategoryDict, self).__init__(col_name_list)
        self.data_dict_base = {"appid": 34654478, "category": "social"}
        self.file_path = "./data/getui_applist_category_dict.txt"


class GetuiApplistTradenameDict(CommonDictFile):
    """getui_applist_tradename_dict"""
    def __init__(self):
        col_name_list = ["appid", "trade1", "trade2"]
        self.file_init_string = ""
        super(GetuiApplistTradenameDict, self).__init__(col_name_list)
        self.data_dict_base = {"appid": 34654478, "trade1": "阅读", "trade2": "阅读"}
        self.file_path = "./data/getui_applist_tradename_dict.txt"
