#!/usr/bin/env python
# -*- coding:gbk -*-
#ocpc_feedback_price_ratio_dict
"""
@author:liyueyang
@copyright:Baidu Inc
@date:
@Desc: ocpc_feedback_price_ratio_dict
@ChangeLog:
"""
from lib.feedasmodule.feedas_common import CommonDictFile
import sys
class OcpcFeedbackPriceRatioDict(CommonDictFile):
    """ocpc_feedback_price_ratio_dict"""
    def __init__(self):
        col_name_list =["unit_id", "price_ratio", "bakup1", "bakup2"]
        self.file_init_string = ""
        super(OcpcFeedbackPriceRatioDict, self).__init__(col_name_list)
        self.data_dict_base = {"unit_id": 9169, "price_ratio": 0.69, "bakup1":1.00, "bakup2":1.00}
        self.file_path = "./data/ocpc_feedback_price_ratio_dict.txt"
