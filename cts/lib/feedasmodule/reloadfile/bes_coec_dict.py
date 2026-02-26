#!/usr/bin/env python
# -*- coding:gbk -*-
#coec_unitid_cvr_dict

"""
@author:zhangyule01
@copyright:Baidu Inc
@date:
@Desc: coec_unitid_cvr_dict
@ChangeLog:
"""
from lib.feedasmodule.feedas_common import CommonDictFile
import sys


class CoecUnitidCvrDict(CommonDictFile):
    """coec_unitid_cvr_dict"""
    def __init__(self):
        col_name_list = ["unitid", "cvr", "pcvr"]
        self.file_init_string = ""
        super(CoecUnitidCvrDict, self).__init__(col_name_list)
        self.data_dict_base = {"unitid": 1, "cvr": 1, "pcvr": 0.11}
        self.file_path = "./data/coec_unitid_cvr_dict.txt"


class CoecTranstypeTrade2CmatchDict(CommonDictFile):
    """coec transtype trade2 cmatch dict"""
    def __init__(self):
        col_name_list = ['transtype', 'trade2', 'cmatch', 'cvr', 'pcvr']
        self.file_init_string = ''
        super(CoecTranstypeTrade2CmatchDict, self).__init__(col_name_list)
        self.data_dict_base = {"transtype": 1, "trade2": 1, 'cmatch': 700, 'cvr':1, "pcvr": 0.11}
        self.file_path = "./data/coec_transtype_trade2_cmatch_dict.txt"
