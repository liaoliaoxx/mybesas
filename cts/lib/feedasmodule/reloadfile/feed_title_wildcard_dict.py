#!/usr/bin/env python
# -*- coding:gbk -*-
#feed_title_wildcard_dict

"""
@author:wangxiaoying
@copyright:Baidu Inc
@date:
@Desc: feed_title_wildcard_dict
@ChangeLog:
"""
from lib.feedasmodule.feedas_common import CommonDictFile
import sys

class region_map(CommonDictFile):
    """region_map"""
    def __init__(self):
        col_name_list =["pid", "cid", "region_name"]
        self.file_init_string = ""
        super(region_map, self).__init__(col_name_list)
	self.data_dict_base = {"pid":"1", "cid":"0", "region_name":"北京"}
        self.file_path = "./data/region_map.txt"

class college_abbr_wildcard_list(CommonDictFile):
    """college_abbr_wildcard_list"""
    def __init__(self):
        col_name_list = ["key","college","college_abbr"]
        self.file_init_string = ""
        super(college_abbr_wildcard_list, self).__init__(col_name_list)
        self.data_dict_base = {"key":"北京大学","college":"北京大学","college_abbr":"北大"}
        self.file_path = "./data/college_abbr_wildcard_list.txt"

class CBGeneralDict(CommonDictFile):
    """词包通用化词典"""
    def __init__(self):
        col_name_list = ["wildcard", "key", "res"]
        self.file_init_string = ""
        super(CBGeneralDict, self).__init__(col_name_list)
        self.data_dict_base = {"key":"#{年龄}", "key":"1", "res":"95后"}
        self.file_path = "./data/cibao_general_dict.txt"

class CBBaseInfoDict(CommonDictFile):
    """词包基础信息词典"""
    def __init__(self):
        col_name_list = ["wildcard", "type_id", "default_value"]
        self.file_init_string = ""
        super(CBBaseInfoDict, self).__init__(col_name_list)
        self.data_dict_base = {"wildcard":"#{年龄}", "type_id":1, "default_value":"80后"}
        self.file_path = "./data/cibao_base_info_dict.txt"

class LBSContainDict(CommonDictFile):
    """LBS通配符匹配词典"""
    def __init__(self):
        col_name_list = ["wildcard", "wildcard_be_contained"]
        self.file_init_string = ""
        super(LBSContainDict, self).__init__(col_name_list)
        self.data_dict_base = {"wildcard":"重庆", "wildcard_be_contained":"观音桥"}
        self.file_path = "./data/lbs_contain_dict.txt"
