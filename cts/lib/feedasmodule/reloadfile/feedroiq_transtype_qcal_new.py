#!/usr/bin/env python
# -*- coding:gbk -*-
#feed_roiq_idmapping_dict
"""
@author:zhangxuepei
@copyright:Baidu Inc
@date: 
@Desc: transtype roiq calibration
@ChangeLog:
"""
from lib.feedasmodule.feedas_common import CommonDictFile
import sys

class TranstypeQcalDictNew(CommonDictFile):
    """ init qcal dict """
    def __init__(self):
        col_name_list =["trans_type", "src_id", "id_type", "id", "ratio"]
        self.file_init_string = ""
        super(TranstypeQcalDictNew, self).__init__(col_name_list)
        self.data_dict_base = {"trans_type": 42, "src_id": 1092, "id_type": 2, "id": 30894843, "ratio": 0.3}
        self.file_path = "./data/feedroiq_transtype_qcal_new_dict.txt"
