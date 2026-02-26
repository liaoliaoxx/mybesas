# -*- coding:gbk -*-
"""
@author:mengyuwei
@copyright:Baidu Inc
@date:
@Desc: bes_tu_to_min_cpm_dict
@ChangeLog:
"""
from lib.feedasmodule.feedas_common import CommonDictFile
import sys
class BesTuToMinCpmDict(CommonDictFile):
    """ BesTuToMinCpmDict """
    def __init__(self):
        col_name_list = ["tu", "min_cpm"]
        self.file_init_string = ""
        super(BesTuToMinCpmDict, self).__init__(col_name_list)
        self.data_dict_base = {"tu":"1288_tu", "min_cpm":"100"}
        self.file_path = "./data/bes_tu_to_min_cpm_dict.txt"
