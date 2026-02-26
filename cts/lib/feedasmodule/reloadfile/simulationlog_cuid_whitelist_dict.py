#!/usr/bin/env python
# -*- coding:gbk -*-
# huichuan_level_dict

"""
@author:liuqi19
@copyright:Baidu Inc
@date:
@Desc: simulationlog_cuid_whitelist_dict
@ChangeLog:
"""

from lib.feedasmodule.feedas_common import CommonDictFile
import sys

class SimulationlogCuidWhitelistDict(CommonDictFile):
    """simulationlog_cuid_whitelist""" 
    def __init__(self):
        col_name_list = ["cuid"]
        self.file_init_string = ""
        super(SimulationlogCuidWhitelistDict, self).__init__(col_name_list)
        self.data_dict_base = {"cuid":"0000000"}
        self.file_path = "./data/simulationlog_cuid_whitelist_dict.txt"
