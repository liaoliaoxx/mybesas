#!/usr/bin/env python
# -*- coding:gbk -*-
#feed_storyline_dict

"""
@author:chenfei11
@copyright:Baidu Inc
@date:
@Desc: feed_storyline_dict
@ChangeLog:
"""
from lib.feedasmodule.feedas_common import CommonDictFile
import sys


class FeedStorylineDict(CommonDictFile):
    """feed_storyline_dict"""
    def __init__(self):
        col_name_list =["idea_id", "version", "title", "image_url0", "image_url1", "image_url2"]
        self.file_init_string = ""
        super(FeedStorylineDict, self).__init__(col_name_list)
        self.data_dict_base = {"idea_id":222, "version":0, "title":"90后车", \
                "image_url0":"pic0", "image_url1":"pic1", "image_url2":"pic2"}
        self.file_path = "./data/feed_storyline_dict.txt"
