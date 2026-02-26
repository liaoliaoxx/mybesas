# -*- coding:gbk -*-
"""
@author:liuyakun01
@copyright:Baidu Inc
@date: 20200804
"""
from lib.feedasmodule.feedas_common import CommonDictFile
import sys

class ImeiWhiteDict(CommonDictFile):
    """imei_white"""
    def __init__(self):
        col_name_list =["imei"]
        self.file_init_string = ""
        super(ImeiWhiteDict, self).__init__(col_name_list)
        self.data_dict_base = {"imei":"12345"}
        self.file_path = "./data/simulationlog_imei_whitelist_dict.txt"
