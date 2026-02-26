#!/usr/bin/env python
# -*- coding:gbk -*-

"""
@author: zhouzhiyong03
@copyright: Baidu Inc
@date: 2022.03.16
@Desc: record_crowd_info_dict
"""

from lib.feedasmodule.feedas_common import CommonDictFile
import sys

class RecordCrowdInfoDict(CommonDictFile):
    """RecordCrowdInfoDict"""
    def __init__(self):
        col_name_list = ["crowd_id", "record_index"]
        self.file_init_string = ""
        super(RecordCrowdInfoDict, self).__init__(col_name_list)
        self.data_dict_base = {"crowd_id": 12345, "record_index": 1}
        self.file_path = "./data/record_crowd_info_dict.txt"

