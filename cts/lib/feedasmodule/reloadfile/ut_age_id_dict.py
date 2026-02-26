#!/usr/bin/env python
# -*- coding:gbk -*-
#feed_title_wildcard_dict

"""
@author:wangxiaoying
@copyright:Baidu Inc
@date:
@Desc: ut_age_id_dict
@ChangeLog:
"""
from lib.feedasmodule.feedas_common import CommonDictFile
import sys

class ut_age_id_dict(CommonDictFile):
    """ut_age_id_dict"""
    def __init__(self):
        col_name_list =["age_id", "new_age_id"]
        self.file_init_string = ""
        super(ut_age_id_dict, self).__init__(col_name_list)
	self.data_dict_base = {"age_id":"1", "new_age_id":"1"}
        self.file_path = "./data/ut_age_id_map.txt"
