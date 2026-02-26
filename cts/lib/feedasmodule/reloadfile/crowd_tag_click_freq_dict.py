# -*- coding:gbk -*-
"""
@author:liuyakun01
@copyright:Baidu Inc
@date: 20210127
"""
from lib.feedasmodule.feedas_common import CommonDictFile
import sys
class CrowdTagClickFreqDict(CommonDictFile):
    """crowd_tag_click_freq_dict"""
    def __init__(self):
        col_name_list =["tag", "eshow_count", "eshow_freq_time_interval", "click_count", "click_freq_time_interval"]
        self.file_init_string = ""
        super(CrowdTagClickFreqDict, self).__init__(col_name_list)
        self.data_dict_base = {"tag":676, "eshow_count":676786, 
                                "eshow_freq_time_interval":100, "click_count": 88877, "click_freq_time_interval": 7888}
        self.file_path = "./data/crowd_tag_click_freq_dict.txt"