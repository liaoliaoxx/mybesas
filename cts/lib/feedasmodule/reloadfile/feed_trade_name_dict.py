#!/usr/bin/env python
# -*- coding:gbk -*-
#ocpc_api_dict

"""
@author:yangziqiang
@copyright:Baidu Inc
@date:
@Desc: feed_trade_name_dict
@ChangeLog:
"""
from lib.feedasmodule.feedas_common import CommonDictFile
import sys

class feed_trade_name_dict(CommonDictFile):
    """feed_trade_name_dict"""
    def __init__(self):
        col_name_list =["trade_id", "trade_name"]
        self.file_init_string = ""
        super(feed_trade_name_dict, self).__init__(col_name_list)
        self.data_dict_base = {"trade_id":5101, "trade_name":"安保服务"}
        self.file_path = "./data/feed_trade_name_dict.txt"

class trade_user_portrait_dict(CommonDictFile):
    """trade_user_portrait_dict"""
    def __init__(self):
        col_name_list =["trade_id", "user_portrait"]
        self.file_init_string = ""
        super(trade_user_portrait_dict, self).__init__(col_name_list)
        self.data_dict_base = {"trade_id":80, "user_portrait":"https://www.baidu.com/"}
        self.file_path = "./data/trade_user_portrait_dict.txt"
