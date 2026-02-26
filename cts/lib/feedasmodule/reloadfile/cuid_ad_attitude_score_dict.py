#!/usr/bin/env python
# -*- coding:gbk -*-
#cuid_ad_attitude_score_dict

"""
@author:luojianhui
@copyright:Baidu Inc
@date:
@Desc: cuid_ad_attitude_score_dict
@ChangeLog:
"""
from lib.feedasmodule.feedas_common import CommonDictFile
import sys

class cuid_ad_attitude_score_dict(CommonDictFile):
    """cuid_ad_attitude_score_dict"""
    def __init__(self):
        col_name_list = ["cuid", "score"]
        self.file_init_string = ""
        super(feed_ideaid_video_dict, self).__init__(col_name_list)
        self.data_dict_base = {
            "cuid": "8171286F25C5558011488E884DC58D48|290385530503568",
            "score":5
        } 
        self.file_path = "./data/cuid_ad_attitude.dat"
