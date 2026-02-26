# -*- coding:gbk -*-
"""
@author:liuyakun01
@copyright:Baidu Inc
@date: 20210127
"""
from lib.feedasmodule.feedas_common import CommonDictFile
import sys
class BesBrandSortRatioSupport(CommonDictFile):
    """bes_brand_sort_ratio_support"""
    def __init__(self):
        col_name_list =["cmatch", "userid", "device_brand_id", "adv_bid_ratio"]
        self.file_init_string = ""
        super(BesBrandSortRatioSupport, self).__init__(col_name_list)
        self.data_dict_base = {"cmatch":672, "userid":1234, 
                                "device_brand_id":1, "adv_bid_ratio":1.0}
        self.file_path = "./data/bes_brand_sort_ratio_support.txt"