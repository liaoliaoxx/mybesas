#!/usr/bin/env python
# -*- coding:gbk -*-

"""
@author: zhangshiyang02
@copyright: Baidu Inc
@date: 2020.03.25
@Desc: automedia_miningtype_userid_dict
"""

from lib.feedasmodule.feedas_common import CommonDictFile
import sys

class AutoMediaMiningtypeUseridDict(CommonDictFile):
    """AutoMediaMiningtypeUseridDict"""
    def __init__(self):
        col_name_list = ["bes_target_tag", "tag_priority", "tag_mining_type", "user_id"]
        self.file_init_string = ""
        super(AutoMediaMiningtypeUseridDict, self).__init__(col_name_list)
        self.data_dict_base = {"bes_target_tag":51004001,
                               "tag_priority":1021,
                               "tag_mining_type":2001,
                               "user_id":[]}
        self.file_path = "./data/automedia_miningtype_userid_dict.txt"

class AutoMediaTagToAppsidDict(CommonDictFile):
    """AutoMediaTagToAppsidDict"""
    def __init__(self):
        col_name_list = ["bes_target_tag", "app_sid"]
        self.file_init_string = ""
        super(AutoMediaTagToAppsidDict, self).__init__(col_name_list)
        self.data_dict_base = {"bes_target_tag":11001,
                               "app_sid": '1288_appsid'}
        self.file_path = "./data/automedia_tag_to_appsid_dict.txt"

class BesRemarkTagDict(CommonDictFile):
    """BesRemarkTagDict"""
    def __init__(self):
        col_name_list = ["device_id", "bes_target_tag"]
        self.file_init_string = ""
        super(BesRemarkTagDict, self).__init__(col_name_list)
        self.data_dict_base = {"device_id": "12345", "bes_target_tag": 11001}
        self.file_path = "./data/bes_remark_tag_dict.txt"

