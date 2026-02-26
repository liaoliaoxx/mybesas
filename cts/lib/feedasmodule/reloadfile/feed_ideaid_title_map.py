#!/usr/bin/env python
# -*- coding:gbk -*-
#feed_ideaid_title_map

"""
@author:zhangfan
@copyright:Baidu Inc
@date:
@Desc: feed_ideaid_title_map
@ChangeLog:
"""
from lib.feedasmodule.feedas_common import CommonDictFile
import sys


class feed_ideaid_title_map(CommonDictFile):
    """feed_ideaid_title_map"""
    def __init__(self):
        col_name_list =["idea_id", "title"]
        self.file_init_string = ""
        super(feed_ideaid_title_map, self).__init__(col_name_list)
        self.data_dict_base = {"idea_id":222, "title":"90后车"}
        self.file_path = "./data/feed_ideaid_title_map.txt"
