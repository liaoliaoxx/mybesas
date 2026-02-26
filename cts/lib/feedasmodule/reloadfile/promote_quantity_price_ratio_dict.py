#!/usr/bin/env python
# -*- coding:gbk -*-
#promote_quantity_price_ratio_dict
"""
@author:liyueyang
@copyright:Baidu Inc
@date:
@Desc: promote_quantity_price_ratio_dict
@ChangeLog:
"""
from lib.feedasmodule.feedas_common import CommonDictFile
import sys
class PromoteQuantityPriceRatioDict(CommonDictFile):
    """promote_quantity_price_ratio_dict"""
    def __init__(self):
        col_name_list =["unit_id", "price_ratio"]
        self.file_init_string = ""
        super(PromoteQuantityPriceRatioDict, self).__init__(col_name_list)
        self.data_dict_base = {"unit_id": 3008, "price_ratio": 0.93}
        self.file_path = "./data/promote_quantity_price_ratio_dict.txt"
