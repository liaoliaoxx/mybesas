#!/usr/bin/env python
# -*- coding:gbk -*-
#black_cuid_tag_list_dict

"""
@author:weipingjie
@copyright:Baidu Inc
@date:
@Desc: black_cuid_tag_list_dict
@ChangeLog:
"""
from lib.feedasmodule.feedas_common import CommonDictFile
import sys


class BlackCuidTagListDict(CommonDictFile):
    """ black_cuid_tag_list_dict"""
    def __init__(self):
        col_name_list =["cuid", "tag"]
        self.file_init_string = ""
        super(BlackCuidTagListDict, self).__init__(col_name_list)
        self.data_dict_base = {"cuid": "123456", "tag": 111}
        self.file_path = "./data/black_cuid_tag_list_dict.txt"
