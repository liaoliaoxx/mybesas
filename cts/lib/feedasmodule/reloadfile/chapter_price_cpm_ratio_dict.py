# Copyright (c) 2019 Baidu.com, Inc. All Rights Reserved

"""
 * @file plan_id_random_show_dict.py
 * @author zhijun(com@baidu.com)
 * @date 2019/11/13 22:03:48
 * @brief 
"""

from lib.feedasmodule.feedas_common import CommonDictFile
import sys
class ChapterPriceCpmRatioDict(CommonDictFile):
    """chapter_price_cpm_ratio_dict""" 
    def __init__(self):
        col_name_list = ["cmatch", "os_id", "chapter_price", "ratio"]
        self.file_init_string = ""
        super(ChapterPriceCpmRatioDict, self).__init__(col_name_list)
        self.data_dict_base = {"cmatch":913, "os_id":1, "chapter_price":1, "ratio":0.01}
        self.file_path ="./data/chapter_price_cpm_ratio_dict.txt"
