#!/usr/bin/env python
# -*- coding:gbk -*-
# intentservice_tuappsid_whitelist_dict

"""
@author:menjunyi
@copyright:Baidu Inc
@date:
@Desc: intentservice_tuappsid_whitelist_dict
@ChangeLog:
"""

from lib.feedasmodule.feedas_common import CommonDictFile
import sys

class IntentServiceTuAppsidWhiteListDict(CommonDictFile):
    """IntentServiceTuAppsidWhiteListDict""" 
    def __init__(self):
        col_name_list = ["cmatch", "tu", "appsid"]
        self.file_init_string = ""
        super(IntentServiceTuAppsidWhiteListDict, self).__init__(col_name_list)
        self.data_dict_base = {"cmatch":700, "tu":"[\ttu1\ttu2\t]", "appsid": "[\tappdis1\tappsid2\t]"}
        self.file_path = "./data/intentservice_tuappsid_whitelist_dict.txt"
