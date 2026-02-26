#!/usr/bin/env python
# -*- coding: gbk -*-

################################################################################
#
# Copyright (c) 2020 Baidu.com, Inc. All Rights Reserved
#
################################################################################

"""
This module provide service.

Author:xuanshiyang
Date:   2020/03/31 17:19:15
"""

from lib.feedasmodule.feedas_common import CommonDictFile
import sys


class FeedRoiqUnitidHistoryCvr(CommonDictFile):
    """feed roiq unitid history cvr """
    def __init__(self):
        col_name_list =["name", "unitid_cvr"]
        self.file_init_string = ""
        super(FeedRoiqUnitidHistoryCvr, self).__init__(col_name_list)
        self.data_dict_base = {"name": "123123", "unitid_cvr": "0.001\t0.002\t0.003"}
        self.file_path = "./data/feed_roiq_unitid_history_cvr.txt"
