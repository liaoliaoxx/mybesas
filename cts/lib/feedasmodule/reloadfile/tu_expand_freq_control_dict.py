#!/usr/bin/env python
# -*- coding:gbk -*-

"""
@author: zhangshiyang02
@copyright: Baidu Inc
@date: 2019.08.23
@Desc: tu_expand_freq_control_dict
"""

from lib.feedasmodule.feedas_common import CommonDictFile
import sys

class TuExpandFreqControlDict(CommonDictFile):
    """TuExpandFreqControlDict"""
    def __init__(self):
        col_name_list = ["tu", "cmatch_expand", "appsid_expand", "tu_expand", "freq_control_id", "time_interval"]
        self.file_init_string = ""
        super(TuExpandFreqControlDict, self).__init__(col_name_list)
        self.data_dict_base = {"tu":"1092_tu", "cmatch_expand":[], "appsid_expand":[], "tu_expand":[],
                               "freq_control_id":"ideaid", "time_interval":300}
        self.file_path = "./data/tu_expand_freq_control_dict.txt"
