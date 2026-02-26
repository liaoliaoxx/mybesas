#!/usr/bin/env python
# -*- coding:gbk -*-
"""
@author:wuliang09
@copyright:Baidu Inc
@date:
@Desc: 
@ChangeLog:
"""
from lib.feedasmodule.feedas_common import CommonDictFile
import sys
class BesThirdAdxAdcpmRatio(CommonDictFile):
    """bes_media_max_cpm_dict"""
    def __init__(self):
        col_name_list = ["app_sid", "tu", "ad_cpm_ratio"]
        self.file_init_string = ""
        super(BesThirdAdxAdcpmRatio, self).__init__(col_name_list)
        self.data_dict_base = {"app_sid":"fccc8378", "tu":"*", "ad_cpm_ratio":0.6}
        self.file_path = "./data/bes_third_adx_adcpm_ratio.txt"
