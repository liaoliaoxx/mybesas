#!/usr/bin/env python
# -*- coding:gbk -*-
#feed_userid_subject_map

"""
@author:liuxianzhao
@copyright:Baidu Inc
@date:
@Desc: feed_userid_subject_map
@ChangeLog:
"""
from lib.feedasmodule.feedas_common import CommonDictFile
import sys

class FeedUseridSubjectMap(CommonDictFile):
    """feed_userid_subject_map"""
    def __init__(self):
        col_name_list =["user_id", "subject"]
        self.file_init_string = ""
        super(FeedUseridSubjectMap, self).__init__(col_name_list)
        self.data_dict_base = {"user_id":5, "subject":"锐步"}
        self.file_path = "./data/feed_userid_subject_map.txt"
