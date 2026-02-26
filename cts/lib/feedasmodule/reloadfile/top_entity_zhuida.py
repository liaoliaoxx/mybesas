#!/usr/bin/env python
# -*- coding:gbk -*-
# user_tag_based_eshow_ratio_dict

"""
@author:huoyuming
@copyright:Baidu Inc
@date:
@Desc: top_entity_zhuida
@ChangeLog:
"""

from lib.feedasmodule.feedas_common import CommonDictFile
import sys

class TopEntityZhuida(CommonDictFile):
    """ums_advanced_user_dict""" 
    def __init__(self):
        col_name_list = ["entity", "thr", "min_num"]
        self.file_init_string = ""
        super(TopEntityZhuida, self).__init__(col_name_list)
        self.data_dict_base = {"entity":"游戏", "thr":3, "min_num":2}
        self.file_path = "./data/top_entity_zhuida.txt"
