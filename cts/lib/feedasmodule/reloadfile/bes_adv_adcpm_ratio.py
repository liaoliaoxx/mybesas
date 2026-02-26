#!/usr/bin/env python
# -*- coding:utf-8 -*-
"""
@author:zhaotao03
@copyright:Baidu Inc
@date:2022
@Desc: 
@ChangeLog:
"""
from lib.feedasmodule.feedas_common import CommonDictFile
import sys
class BesAdvAdcpmRatio(CommonDictFile):
    """bes_media_max_cpm_dict"""
    def __init__(self):
        col_name_list = ["app_sid", "tu", "ad_cpm_ratio"]
        self.file_init_string = ""
        super(BesAdvAdcpmRatio, self).__init__(col_name_list)
        self.data_dict_base = {"app_sid":"fccc8378", "tu":"*", "ad_cpm_ratio":0.6}
        self.file_path = "./data/bes_adv_adcpm_ratio.txt"

