#!/usr/bin/env python
# -*- coding:gbk -*-
#bes_idmapping_feature
"""
@author:yanggang09
@copyright:Baidu Inc
@date: 
@Desc: idmapping feature for bes
@ChangeLog:
"""
from lib.feedasmodule.feedas_common import CommonDictFile
import sys
class BesIdMappingFeature(CommonDictFile):
    """bes idmapping feature dict"""
    def __init__(self):
        col_name_list =["id_type", "id", "bes_mp_userid", "bes_mp_planid", "bes_mp_unitid", "bes_mp_ideaid", 
        "bes_mp_transid", "bes_mp_mtid", "bes_mp_brand", "bes_mp_title", "bes_mp_transtype", "bes_mp_deeptranstype"]
        self.file_init_string = ""
        super(BesIdMappingFeature, self).__init__(col_name_list)
        self.data_dict_base = {"id_type": 5, "id": 207298720539, "bes_mp_userid": 31542791, 
            "bes_mp_planid": 138832650, "bes_mp_unitid": 5235010427, "bes_mp_ideaid": 205244370973, 
            "bes_mp_transid": 1, "bes_mp_mtid": 1, "bes_mp_brand": "wifi", "bes_mp_title": "wifi title",
            "bes_mp_transtype": 4, "bes_mp_deeptranstype": 28}
        self.file_path = "./data/bes_idmapping_feature.txt"
