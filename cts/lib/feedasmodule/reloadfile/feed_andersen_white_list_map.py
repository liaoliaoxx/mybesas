#!/usr/bin/env python
# -*- coding:gbk -*-
#feed_ideaid_image_map

"""
@author:liugang06
@copyright:Baidu Inc
@date:
@Desc: feed_ideaid_image_map
@ChangeLog:
"""
from lib.feedasmodule.feedas_common import CommonDictFile
import sys

class feed_andersen_white_list_map(CommonDictFile):
    """feed_andersen_white_list_map"""
    def __init__(self):
        col_name_list =["id_type", "white_list_id"]
        self.file_init_string = ""
        super(feed_andersen_white_list_map, self).__init__(col_name_list)
        self.data_dict_base = {"id_type":1, "white_list_id":11}
        self.file_path = "./data/andersen_white_list.txt"
