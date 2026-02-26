#!/usr/bin/env python
# -*- coding:gbk -*-
#feed_convprofile_dict

"""
@author:jinghui
@copyright:Baidu Inc
@date:
@Desc: K12PriceFeature
@ChangeLog:
"""
from lib.feedasmodule.feedas_common import CommonDictFile
import sys


class K12WhitelistUnitidSrcid(CommonDictFile):
    """K12WhitelistUnitidSrcid"""
    def __init__(self):
        col_name_list =["unit_id", "src_id"]
        self.file_init_string = ""
        super(K12WhitelistUnitidSrcid, self).__init__(col_name_list)
        self.data_dict_base = {"unit_id": 123111123, "src_id": 1092}
        self.file_path = "./data/k12_whitelist_unitid_srcid.txt"
        

class K12flqUseridWhitelist(CommonDictFile):
    """K12flqUseridWhitelist"""
    def __init__(self):
        col_name_list =["user_id"]
        self.file_init_string = ""
        super(K12flqUseridWhitelist, self).__init__(col_name_list)
        self.data_dict_base = {"user_id": 1234}
        self.file_path = "./data/k12flq_userid_whitelist.txt"

class K12FLExpInfo(CommonDictFile):
    """K12FLExpInfo"""
    def __init__(self):
        col_name_list =["user_id", "exp_ids"]
        self.file_init_string = ""
        super(K12FLExpInfo, self).__init__(col_name_list)
        self.data_dict_base = {"user_id": 1234, "exp_ids": "1_1,2_3"}
        self.file_path = "./data/k12fl_expinfo.txt"


