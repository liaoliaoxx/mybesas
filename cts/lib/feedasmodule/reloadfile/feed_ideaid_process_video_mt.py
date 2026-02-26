#!/usr/bin/env python
# -*- coding:gbk -*-
#feed_ideaid_process_mt_video

"""
@author:luojianhui
@copyright:Baidu Inc
@date:
@Desc: feed_ideaid_process_video_mt_dict
@ChangeLog:
"""
from lib.feedasmodule.feedas_common import CommonDictFile
import sys

class feed_ideaid_video_dict(CommonDictFile):
    """feed_ideaid_video_dict"""
    def __init__(self):
        col_name_list =["idea_id",
                "mt_id_ori", 
                "mt_id_overwrite",
                "mt_json_overwrite",
                "discount_ratio",
                "is_cpv_mode",
                "is_filter",
                "bid_discount_ratio",
                "android_version",
                "ios_version",
                ]
        self.file_init_string = ""
        super(feed_ideaid_video_dict, self).__init__(col_name_list)
        self.data_dict_base = {"idea_id":2,
                "mt_id_ori":16516,
                "mt_id_overwrite":16516,
                "mt_json_overwrite":"{}",
                "discount_ratio":0.5,
                "is_cpv_mode":1,
                "is_filter":0,
                "bid_discount_ratio":0.6,
                "android_version":'0',
                "ios_version":'0',
                }
        self.file_path = "./data/feed_ideaid_video_dict.txt"
