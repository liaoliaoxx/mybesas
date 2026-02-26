#!/usr/bin/env python
# -*- coding:gbk -*-

"""
@author: yangying16
@copyright: Baidu Inc
@date: 2019.12.25
@Desc: yangying16_ad_unitid_to_article_info_dict
"""

from lib.feedasmodule.feedas_common import CommonDictFile
import sys

class AdUnitidToArticleInfoDict(CommonDictFile):
    """AdUnitidToArticleInfoDict"""
    def __init__(self):
        col_name_list = ["unit_id", "article_nid", "article_sign"]
        self.file_init_string = ""
        super(AdUnitidToArticleInfoDict, self).__init__(col_name_list)
        self.data_dict_base = {"unit_id":1, "article_nid":[], "article_sign":[]}
        self.file_path = "./data/ad_unitid_to_article_info_dict.txt"
