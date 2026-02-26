#!/usr/bin/env python
# -*- coding:gbk -*-
#coec_unitid_cvr_dict

"""
@author:miaohaiwei
@copyright:Baidu Inc
@date:
@Desc: coec_unitid_cvr_dict
@ChangeLog:
"""
from lib.feedasmodule.feedas_common import CommonDictFile
import sys


class BesLooklieCrowdsDict(CommonDictFile):
    """coec_unitid_cvr_dict"""
    def __init__(self):
        col_name_list = ["crowd_id"]
        self.file_init_string = ""
        super(BesLooklieCrowdsDict, self).__init__(col_name_list)
        self.data_dict_base = {"crowd_id": 1}
        self.file_path = "./data/bes_looklike_crowds_dict.txt"

