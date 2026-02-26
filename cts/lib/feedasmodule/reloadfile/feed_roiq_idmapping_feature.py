#!/usr/bin/env python
# -*- coding:gbk -*-
#feed_roiq_idmapping_dict
"""
@author:zhangxuepei
@copyright:Baidu Inc
@date: 
@Desc: idmapping feature for roiq
@ChangeLog:
"""
from lib.feedasmodule.feedas_common import CommonDictFile
import sys
class RoiqIdMappingFeature(CommonDictFile):
    """feed conv coec"""
    def __init__(self):
        col_name_list =["id_type", "id", "mp_userid", "mp_planid", "mp_unitid", "mp_ideaid", 
        "mp_transid", "mp_mtid", "mp_brand", "mp_title"]
        self.file_init_string = ""
        super(RoiqIdMappingFeature, self).__init__(col_name_list)
        self.data_dict_base = {"id_type": 2, "id": 425778412, "mp_userid": 123456, 
            "mp_planid": 789456, "mp_unitid": 123123, "mp_ideaid": 798465132, 
            "mp_transid": 146258, "mp_mtid": 52, "mp_brand": "tulong", "mp_title": "baodao" }
        self.file_path = "./data/roiq_idmapping_feature.txt"
