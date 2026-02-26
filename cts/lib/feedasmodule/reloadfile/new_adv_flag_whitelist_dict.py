#!/usr/bin/env python
# -*- coding:gbk -*-
#new_adv_flag_whitelist_dict
"""
@author:liyueyang
@copyright:Baidu Inc
@date:
@Desc: new_adv_flag_whitelist_dict
@ChangeLog:
"""
from lib.feedasmodule.feedas_common import CommonDictFile
import sys
class NewAdvFlagWhitelistDict(CommonDictFile):
    """new_adv_flag_whitelist_dict"""
    def __init__(self):
        col_name_list =["adv_id", "id_type", "bakup1", "bakup2"]
        self.file_init_string = ""
        super(NewAdvFlagWhitelistDict, self).__init__(col_name_list)
        self.data_dict_base = {"adv_id": 10524, "id_type": 1, "bakup1": "testabc", "bakup2":0.98}
        self.file_path = "./data/new_adv_flag_whitelist_dict.txt"
