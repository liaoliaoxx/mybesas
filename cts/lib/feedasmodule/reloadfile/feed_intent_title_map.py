#!/usr/bin/env python
# -*- coding:gbk -*-
#feed_ideaid_title_map

"""
@author:zhouhao07   
@copyright:Baidu Inc
@date:
@Desc: feed_intent_title_map
@ChangeLog:
"""
from lib.feedasmodule.feedas_common import CommonDictFile
import sys


class FeedIntentTitleMap(CommonDictFile):
    """feed_intent_title_map"""
    def __init__(self):
        col_name_list =["idea_id", "word", "title"]
        self.file_init_string = ""
        super(FeedIntentTitleMap, self).__init__(col_name_list)
        self.data_dict_base = {"idea_id": 222, "word": "query", "title": "90后车"}
        self.file_path = "./data/feed_intent_title_map.txt"
