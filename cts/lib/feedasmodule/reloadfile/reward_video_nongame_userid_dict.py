#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: hengleike
@copyright: Baidu Inc
@date: 2019.03.12
""" 

from lib.feedasmodule.feedas_common import CommonDictFile

class RewardVideoNongameUseridDict(CommonDictFile):
    """reward video nongame userid dict""" 

    def __init__(self):
        col_name_list = ["user_id"]
        self.file_init_string = ""
        super(RewardVideoNongameUseridDict, self).__init__(col_name_list)
        self.file_path = "./data/reward_video_nongame_userid_dict.txt" 
