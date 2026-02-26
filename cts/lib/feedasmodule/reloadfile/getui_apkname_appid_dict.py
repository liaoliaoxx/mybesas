#!/usr/bin/env python
# -*- coding:gbk -*-
#coec_unitid_cvr_dict
"""
@author:wangwenjing05
@copyright:Baidu Inc
@date:
@Desc: getui_apkname_appid_dict
@ChangeLog:
"""
from lib.feedasmodule.feedas_common import CommonDictFile
import sys
class GetuiApknameAppidDict(CommonDictFile):
    """getui_apkname_appid_dict"""
    def __init__(self):
        col_name_list = ["apkname", "appid"]
        self.file_init_string = ""
        super(GetuiApknameAppidDict, self).__init__(col_name_list)
        self.data_dict_base = {"apkname": "ss.baidu.com", "id": 74520999}
        self.file_path = "./data/getui_apkname_appid_dict.txt"
