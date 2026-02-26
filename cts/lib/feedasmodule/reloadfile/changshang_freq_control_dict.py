#!/usr/bin/env python
# -*- coding:gbk -*-

"""
@author: zhangshiyang02
@copyright: Baidu Inc
@date: 2019.10.25
@Desc: changshang_freq_control_dict
"""

from lib.feedasmodule.feedas_common import CommonDictFile
import sys

class ChangshangFreqControlDict(CommonDictFile):
    """ChangshangFreqControlDict"""
    def __init__(self):
        col_name_list = ["tu", "changshang_bes_freq_type",
                         "changshang_cmatch_expand", "changshang_appsid_expand", "changshang_tu_expand",
                         "changshang_upin_time_interval", "changshang_upin_userid_time_interval",
                         "changshang_upin_ideaid_time_interval", "changshang_upin_planid_time_interval",
                         "changshang_upin_winfo_time_interval", "changshang_upin_title_time_interval",
                         "changshang_upin_query_time_interval", "changshang_upin_subject_freq_time_interval",
                         "changshang_upin_reserved1_time_interval", "changshang_upin_reserved2_time_interval",
                         "changshang_upin_reserved3_time_interval"]
        self.file_init_string = ""
        super(ChangshangFreqControlDict, self).__init__(col_name_list)
        self.data_dict_base = {"tu":"1301_tu", "changshang_bes_freq_type":1,
                               "changshang_cmatch_expand":[], "changshang_appsid_expand":[], "changshang_tu_expand":[],
                               "changshang_upin_time_interval":14400,
                               "changshang_upin_userid_time_interval":0,
                               "changshang_upin_ideaid_time_interval":300,
                               "changshang_upin_planid_time_interval":0,
                               "changshang_upin_winfo_time_interval":0,
                               "changshang_upin_title_time_interval":14400,
                               "changshang_upin_query_time_interval":14400,
                               "changshang_upin_subject_freq_time_interval":0,
                               "changshang_upin_reserved1_time_interval":0,
                               "changshang_upin_reserved2_time_interval":0,
                               "changshang_upin_reserved3_time_interval":0}
        self.file_path = "./data/changshang_freq_control_dict.txt"