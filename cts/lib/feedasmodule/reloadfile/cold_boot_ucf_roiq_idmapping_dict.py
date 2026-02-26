#!/usr/bin/env python
# -*- coding:gbk -*-
#cold_boot_ucf_roiq_idmapping_dict
"""
@author:liyueyang
@copyright:Baidu Inc
@date:
@Desc: cold_boot_ucf_roiq_idmapping_dict
@ChangeLog:
"""
from lib.feedasmodule.feedas_common import CommonDictFile
import sys
class ColdBootUCFRoiqIdMappingFeature(CommonDictFile):
    """ColdBootUCFRoiqIdMappingFeature"""
    def __init__(self):
        col_name_list =["id_type", "id", "cmatch", "ocpc_common_tag", "mp_userid", "mp_planid", "mp_unitid", 
            "mp_ideaid", "mp_transid", "mp_mtid", "mp_brand", "mp_title"]
        self.file_init_string = ""
        super(ColdBootUCFRoiqIdMappingFeature, self).__init__(col_name_list)
        self.data_dict_base = {"id_type": 2, "id": 1001, "cmatch":545, "ocpc_common_tag":4, 
            "mp_userid": 123456, "mp_planid": 789456, "mp_unitid": 123123, "mp_ideaid": 798465132, 
            "mp_transid": 146258, "mp_mtid": 52, "mp_brand": "tulong", "mp_title": "baodao"}
        self.file_path = "./data/cold_boot_ucf_roiq_idmapping_feature.txt"
