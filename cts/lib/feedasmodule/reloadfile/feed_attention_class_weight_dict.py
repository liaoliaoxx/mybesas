#!/usr/bin/env python
# -*- coding:gbk -*-
#feed_attention_class_weight_dict

"""
@author:liyueyang
@copyright:Baidu Inc
@date:
@Desc: feed_attention_class_weight_dict
@ChangeLog:
"""
from lib.feedasmodule.feedas_common import CommonDictFile
import sys


class FeedAttentionClassWeightDict(CommonDictFile):
    """feed_attention_class_weight_dict"""
    def __init__(self):
        col_name_list =["attention", "content"]
        self.file_init_string = ""
        super(FeedAttentionClassWeightDict, self).__init__(col_name_list)
        self.data_dict_base = {"attention": "att001", "content": "6 0.3\t4 0.9\t8 0.4"}
        self.file_path = "./data/feed_attention_class_weight_dict.txt"
