#!/usr/bin/env python
# -*- coding:gbk -*-

"""
@author: mengwenlin
@copyright: Baidu Inc
@date: 2022.05.18
@Desc: ecom_cpc_price_ratio_dict
"""

from lib.feedasmodule.feedas_common import CommonDictFile
import sys

class EcomCpcPriceRatioDictNew(CommonDictFile):
    """EcomCpcPriceRatioDictNew"""
    def __init__(self):
        col_name_list = ["exp_id", "id_dim", "id_value", "src_id", "price_ratio", "max_price_bid_ratio", \
            "min_price_bid_ratio", "ctrq_adust_ratio", "cpm_thr_ratio", "ctr_thr_ratio", "minbid_ratio"]
        self.file_init_string = ""
        super(EcomCpcPriceRatioDictNew, self).__init__(col_name_list)
        self.data_dict_base = {}
        self.file_path = "./data/ecom_cpc_price_ratio_dict_new.txt"

