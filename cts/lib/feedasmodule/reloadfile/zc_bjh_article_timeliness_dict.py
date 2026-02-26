#!/usr/bin/env python
# -*- coding:gbk -*-

"""
@author: yangying16
@copyright: Baidu Inc
@date: 2020.05.19
@Desc: yangying16_zc_bjh_article_timeliness_dict
"""

from lib.feedasmodule.feedas_common import CommonDictFile
import sys

class ZcBjhArticleTimelinessDict(CommonDictFile):
    """ZcBjhArticleTimelinessDict"""
    def __init__(self):
        col_name_list = ["article_nid", "public_time", "timeliness"]
        self.file_init_string = ""
        super(ZcBjhArticleTimelinessDict, self).__init__(col_name_list)
        self.data_dict_base = {"article_nid":"1", "public_time":1577808000, "timeliness":604800}
        self.file_path = "./data/zc_bjh_article_timeliness_dict.txt"
