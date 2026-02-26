#!/usr/bin/env python
# -*- coding:gbk -*-
#tag_score_dict

"""
@author:weipingjie
@copyright:Baidu Inc
@date:
@Desc: tag_score_dict
@ChangeLog:
"""
from lib.feedasmodule.feedas_common import CommonDictFile
import sys


class TagScoreDict(CommonDictFile):
    """tag_source_score_dict"""
    def __init__(self):
        col_name_list =["tag", "ocpc_score", "cpc_score"]
        self.file_init_string = ""
        super(TagScoreDict, self).__init__(col_name_list)
        self.data_dict_base = {"tag" :123, "cpc_score": 1.0, "ocpc_score":1.0}
        self.file_path = "./data/tag_score_dict.txt"
