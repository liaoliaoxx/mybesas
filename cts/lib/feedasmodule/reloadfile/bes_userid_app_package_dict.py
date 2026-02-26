#!/usr/bin/env python
# -*- coding:gbk -*-
#coec_unitid_cvr_dict
"""
@author:miaohaiwei
@copyright:Baidu Inc
@date:
@Desc: coec_unitid_cvr_dict
@ChangeLog:
"""
from lib.feedasmodule.feedas_common import CommonDictFile
import sys


class BesUseridAppPackageDict(CommonDictFile):
    """BesUseridAppPackageDict"""
    def __init__(self):
        col_name_list = ["app_sid", "tu", "user_id", "package_name"]
        self.file_init_string = ""
        super(BesUseridAppPackageDict, self).__init__(col_name_list)
        self.data_dict_base = {"app_sid":"1", "tu":"1", "userid":1, "package_name":"baidulite" }
        self.file_path = "./data/bes_userid_app_package_dict.txt"
