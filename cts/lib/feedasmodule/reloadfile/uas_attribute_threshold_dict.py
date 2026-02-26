#!/usr/bin/env python
# -*- coding:gbk -*-

"""
@author: zhangshiyang02
@copyright: Baidu Inc
@date: 2020.02.10
@Desc: uas_attribute_threshold_dict
"""

from lib.feedasmodule.feedas_common import CommonDictFile
import sys

class UasAttributeThresholdDict(CommonDictFile):
    """UasAttributeThresholdDict"""
    def __init__(self):
        col_name_list = ["attribute_name", "attribute_threshold"]
        self.file_init_string = ""
        super(UasAttributeThresholdDict, self).__init__(col_name_list)
        self.data_dict_base = {"attribute_name":"AGE", "attribute_threshold":80}
        self.file_path = "./data/uas_attribute_threshold_dict.txt"

