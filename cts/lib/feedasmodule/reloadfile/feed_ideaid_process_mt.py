#!/usr/bin/env python
# -*- coding:gbk -*-
#feed_ideaid_process_mt_dict

"""
@author:liaojian
@copyright:Baidu Inc
@date:
@Desc: feed_ideaid_process_mt_dict
@ChangeLog:
"""
from lib.feedasmodule.feedas_common import CommonDictFile
import sys

class feed_mt_process_blacllist(CommonDictFile):
    """feed_mt_process_blacllist"""
    def __init__(self):
        col_name_list =["idea_id"]
        self.file_init_string = ""
        super(feed_mt_process_blacllist, self).__init__(col_name_list)
        self.data_dict_base = {"idea_id":2}
        self.file_path = "./data/feed_mt_process_blacllist.txt"

class feed_ideaid_pic_dict_v2(CommonDictFile):
    """pic3_pic1_idea_image_dict"""
    def __init__(self):
        col_name_list =["idea_id", "images"]
        self.file_init_string = ""
        super(feed_ideaid_pic_dict_v2, self).__init__(col_name_list)
        self.data_dict_base = {"idea_id":2, \
                "images":'{"pictures":[{"image":"http://replace1.jpg"}]}'}
        self.file_path = "./data/pic3_pic1_idea_image_dict.txt"

class feed_mt_process_blacllist_v2(CommonDictFile):
    """pic3_pic1_blacklist"""
    def __init__(self):
        col_name_list =["idea_id"]
        self.file_init_string = ""
        super(feed_mt_process_blacllist_v2, self).__init__(col_name_list)
        self.data_dict_base = {"idea_id":2}
        self.file_path = "./data/pic3_pic1_blacklist.txt"

class feed_mt_process_whitelist(CommonDictFile):
    """pic3_pic1_whitelist"""
    def __init__(self):
        col_name_list =["user_id"]
        self.file_init_string = ""
        super(feed_mt_process_whitelist, self).__init__(col_name_list)
        self.data_dict_base = {"user_id":1}
        self.file_path = "./data/pic3_pic1_whitelist.txt"
