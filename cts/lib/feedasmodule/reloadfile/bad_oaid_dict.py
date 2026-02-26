# -*- coding:gbk -*-
"""
@author:liuyakun01
@copyright:Baidu Inc
@date: 20210526
"""
from lib.feedasmodule.feedas_common import CommonDictFile
import sys
class BadOaidDict(CommonDictFile):
    """bad_oaid_dict"""
    def __init__(self):
        col_name_list =["oaid"]
        self.file_init_string = ""
        super(BadOaidDict, self).__init__(col_name_list)
        self.data_dict_base = {"oaid": "test_oaid"}
        self.file_path = "./data/bad_oaid_dict.txt"