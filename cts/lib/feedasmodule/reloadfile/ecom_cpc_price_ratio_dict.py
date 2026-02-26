#!/usr/bin/env python
# -*- coding:gbk -*-

"""
@author: mengwenlin
@copyright: Baidu Inc
@date: 2022.04.27
@Desc: ecom_cpc_price_ratio_dict
"""

from lib.feedasmodule.feedas_common import CommonDictFile
import sys

class EcomCpcPriceRatioDict(CommonDictFile):
    """EcomCpcPriceRatioDict"""
    def __init__(self):
        col_name_list = ["id_dim", "id_value", "src_id", "price_ratio"]
        self.file_init_string = ""
        super(EcomCpcPriceRatioDict, self).__init__(col_name_list)
        self.data_dict_base = {"id_dim": 1, "id_value": 123, "src_id": 0, "price_ratio": 1}
        self.file_path = "./data/ecom_cpc_price_ratio_dict.txt"

