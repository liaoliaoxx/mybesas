#!/usr/bin/env python
# -*- coding:gbk -*-
#wise top query cpm

"""
@author:bianfeifei
@copyright:Baidu Inc
@date:2016-12-09
@Desc: wise query cpm trade dict 
"""
from lib.feedasmodule.feedas_common import CommonDictFile
import sys

class wise_query_cpm_trade_dict(CommonDictFile):
    """wise query cpm trade dict"""
    def __init__(self):
        col_name_list =["query", "cpm", "trade"]
        self.file_init_string = ""
        super(wise_query_cpm_trade_dict, self).__init__(col_name_list)
        self.data_dict_base = {"query":"query", "cpm":100, "trade":1}
        self.file_path = "./data/wise_query_cpm_trade_dict.txt"

class app_frs_query_cpm_trade_dict(CommonDictFile):
    """app_frs_query_cpm_trade_dict"""
    def __init__(self):
        col_name_list =["query", "cpm", "trade"]
        self.file_init_string = ""
        super(app_frs_query_cpm_trade_dict, self).__init__(col_name_list)
        self.data_dict_base = {"query":"query", "cpm":100, "trade":1}
        self.file_path = "./data/app_frs_query_cpm_trade_dict.txt"

class app_pb_query_cpm_trade_dict(CommonDictFile):
    """app_pb_query_cpm_trade_dict"""
    def __init__(self):
        col_name_list =["query", "cpm", "trade"]
        self.file_init_string = ""
        super(app_pb_query_cpm_trade_dict, self).__init__(col_name_list)
        self.data_dict_base = {"query":"query", "cpm":100, "trade":1}
        self.file_path = "./data/app_pb_query_cpm_trade_dict.txt"

class wap_frs_query_cpm_trade_dict(CommonDictFile):
    """wap_frs_query_cpm_trade_dict"""
    def __init__(self):
        col_name_list =["query", "cpm", "trade"]
        self.file_init_string = ""
        super(wap_frs_query_cpm_trade_dict, self).__init__(col_name_list)
        self.data_dict_base = {"query":"query", "cpm":100, "trade":1}
        self.file_path = "./data/wap_frs_query_cpm_trade_dict.txt"

class wap_pb_query_cpm_trade_dict(CommonDictFile):
    """wap_pb_query_cpm_trade_dict"""
    def __init__(self):
        col_name_list =["query", "cpm", "trade"]
        self.file_init_string = ""
        super(wap_pb_query_cpm_trade_dict, self).__init__(col_name_list)
        self.data_dict_base = {"query":"query", "cpm":100, "trade":1}
        self.file_path = "./data/wap_pb_query_cpm_trade_dict.txt"

class hot_query_dict(CommonDictFile):
    """wise query cpm trade dict"""
    def __init__(self):
        col_name_list =["index", "query", "trade"]
        self.file_init_string = ""
        super(hot_query_dict, self).__init__(col_name_list)
        self.data_dict_base = {"index": 1, "query":"query", "trade":1}
        self.file_path = "./data/hot_query_dict.txt"

class tieba_query_dict(CommonDictFile):
    """tieba query cpm trade dict"""
    def __init__(self):
        col_name_list =["query", "src_id", "modified_query"]
        self.file_init_string = ""
        super(tieba_query_dict, self).__init__(col_name_list)
        self.data_dict_base = {"query": "another", "src_id":"1", "modified_query":"abc"}
        self.file_path = "./data/tieba_query_dict.txt"


class tieba_src_forum_trade_dict(CommonDictFile):
    """tieba src forum trade dict"""
    def __init__(self):
        col_name_list =["src_id", "forum", "trades"]
        self.file_init_string = ""
        super(tieba_src_forum_trade_dict, self).__init__(col_name_list)
        self.data_dict_base = {"src_id": "1", "forum":"1", "trades":"1"}
        self.file_path = "./data/tieba_src_forum_trade_dict.txt"


class wise_asq_personal_dict(CommonDictFile):
    """wise asq personal dict"""
        
    def __init__(self):
        col_name_list =["sid", "multi_preq", "ad_url", "as_url", "session_seq", "cookieip_list", "time_list", "term_list", "title_list", "top_freq_query", "top_freq_ip", "top_freq_plsa", "co_sclk_w", "passp_sclk_p", "passp_qry_sclk_p", "passp_sclk_w", "passp_qry_sclk_w"]
        self.file_init_string = ""
        super(wise_asq_personal_dict, self).__init__(col_name_list)
        self.data_dict_base = {"sid": "1", "multi_preq": "1", "ad_url": "1", "as_url": "1", "session_seq": "1", "cookieip_list": "1", "time_list": "1", "term_list": "1", "title_list": "1", "top_freq_query": "1", "top_freq_ip": "1", "top_freq_plsa": "1", "co_sclk_w": "1", "passp_sclk_p": "1", "passp_qry_sclk_p": "1", "passp_sclk_w": "1", "passp_qry_sclk_w": "1"}
        self.file_path = "./data/wise_personal_fea.txt"


class short_attention_query_dict(CommonDictFile):
    """short attention query dict"""
    def __init__(self):
        col_name_list =["attention", "query"]
        self.file_init_string = ""
        super(short_attention_query_dict, self).__init__(col_name_list)
        self.data_dict_base = {"attention": "attention", "query":"query"}
        self.file_path = "./data/short_attention_query_dict.txt"


class page_attention_query_dict(CommonDictFile):
    """page attention query dict"""
    def __init__(self):
        col_name_list =["attention", "query"]
        self.file_init_string = ""
        super(page_attention_query_dict, self).__init__(col_name_list)
        self.data_dict_base = {"attention": "attention", "query":"query"}
        self.file_path = "./data/page_attention_query_dict.txt"


class app_package_cate_dict(CommonDictFile):
    """package name cate dict"""
    def __init__(self):
        col_name_list =["package_name", "category"]
        self.file_init_string = ""
        super(app_package_cate_dict, self).__init__(col_name_list)
        self.data_dict_base = {"package_name": "package_name", "category":"category"}
        self.file_path = "./data/app_package_cate_dict.txt"
