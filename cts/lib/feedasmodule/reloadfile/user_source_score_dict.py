#!/usr/bin/env python
# -*- coding:gbk -*-
#user_source_score_dict

"""
@authorweipingjie:
@copyright:Baidu Inc
@date:
@Desc: user_source_score_dict
@ChangeLog:
"""
from lib.feedasmodule.feedas_common import CommonDictFile
import sys


class UserSourceScoreDict(CommonDictFile):
    """user_source_score_dict"""
    def __init__(self):
        col_name_list =["user_source", "ocpc_score", "cpc_score" ]
        self.file_init_string = ""
        super(UserSourceScoreDict, self).__init__(col_name_list)
        self.data_dict_base = {"user_source" :"123456a", "cpc_score": 1.0, "ocpc_score": 1.0}
        self.file_path = "./data/user_source_score_dict.txt"
