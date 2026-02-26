#!/usr/bin/env python
# -*- coding:gbk -*-

"""
@author:zhangying45
@copyright:Baidu Inc
@date:
@Desc: deeplink_user_freq_dict_scheme
@ChangeLog:
"""

from lib.feedasmodule.feedas_common import CommonDictFile
import sys


class DeeplinkUserFreqDict(CommonDictFile):
    """DeeplinkUserFreqDict"""
    def __init__(self):
        col_name_list = ["srcid", "appsid", "tu", "userid", "freq_time_interval"]
        self.file_init_string = ""
        super(DeeplinkUserFreqDict, self).__init__(col_name_list)
        self.data_dict_base = {"srcid":1288, "appsid":"123456", "tu":"135", "userid":123, "freq_time_interval":12}
        self.file_path = "./data/deeplink_user_freq_dict.txt"


class RoiProductImeiUseridFreqDict(CommonDictFile):
    """
    RoiProductImeiUseridFreqDict
    """
    def __init__(self):
        col_name_list = ["imei", "userid"]
        self.file_init_string = ""
        super(RoiProductImeiUseridFreqDict, self).__init__(col_name_list)
        self.data_dict_base = {"imei":"87654321", "userid":111}
        self.file_path = "./data/crowd_remarket_imei_userid_dict.txt"


class RoiProductClickFreqDict(CommonDictFile):
    """
    RoiProductClickFreqDict
    """
    def __init__(self):
        col_name_list = ["userid", "eshow_count", "eshow_freq_time_interval", "click_count", "click_freq_time_interval"]
        self.file_init_string = ""
        super(RoiProductClickFreqDict, self).__init__(col_name_list)
        self.data_dict_base = {"userid":111, "eshow_count":1, "eshow_freq_time_interval":30, \
                "click_count":3, "click_freq_time_interval":300}
        self.file_path = "./data/crowd_remarket_userid_freq_dict.txt"


class DeeplinkSameCompanyFreqDict(CommonDictFile):
    """
    DeeplinkSameCompanyFreqDict
    """
    def __init__(self):
        col_name_list = ["userid", "company", "freq_time_interval", "need_same_company_freq"]
        self.file_init_string = ""
        super(DeeplinkSameCompanyFreqDict, self).__init__(col_name_list)
        self.data_dict_base = {"userid": 111, "company": "alibaba", \
                    "freq_time_interval": 86400, "need_same_company_freq": False}
        self.file_path = "./data/deeplink_same_company_freq_dict.txt"


class DeeplinkUserListFreqDict(CommonDictFile):
    """
    DeeplinkUserListFreqDict
    """
    def __init__(self):
        col_name_list = ["company", "userid_list"]
        self.file_init_string = ""
        super(DeeplinkUserListFreqDict, self).__init__(col_name_list)
        self.data_dict_base = {"company": "alibaba", "userid_list": "[\t111\t]"}
        self.file_path = "./data/deeplink_user_list_freq_dict.txt"

class DeeplinkNovelCompanyFreqDict(CommonDictFile):
    """
    DeeplinkSameCompanyFreqDict
    """
    def __init__(self):
        col_name_list = ["userid", "company", "freq_time_interval", "need_same_company_freq"]
        self.file_init_string = ""
        super(DeeplinkNovelCompanyFreqDict, self).__init__(col_name_list)
        self.data_dict_base = {"userid": 111, "company": "alibaba", \
                    "freq_time_interval": 86400, "need_same_company_freq": False}
        self.file_path = "./data/deeplink_novel_same_company_freq_dict.txt"


class DeeplinkNovelUserListFreqDict(CommonDictFile):
    """
    DeeplinkUserListFreqDict
    """
    def __init__(self):
        col_name_list = ["company", "userid_list"]
        self.file_init_string = ""
        super(DeeplinkNovelUserListFreqDict, self).__init__(col_name_list)
        self.data_dict_base = {"company": "alibaba", "userid_list": "[\t111\t]"}
        self.file_path = "./data/deeplink_novel_user_list_freq_dict.txt"

class DeeplinkPlanWinfoFreqUserDict(CommonDictFile):
    """
    DeeplinkPlanWinfoFreqUserDict
    """
    def __init__(self):
        col_name_list = ["src_id", "userid", "freq_type"]
        self.file_init_string = ""
        super(DeeplinkPlanWinfoFreqUserDict, self).__init__(col_name_list)
        self.data_dict_base = {"src_id": "1251", "userid": "111", "freq_type": "1"}
        self.file_path = "./data/deeplink_plan_winfo_freq_user_dict.txt"

class VerticalSrcidToGroupDict(CommonDictFile):
    """
    VerticalSrcidToGroupDict
    """
    def __init__(self):
        col_name_list = ["src_id", "group"]
        self.file_init_string = ""
        super(VerticalSrcidToGroupDict, self).__init__(col_name_list)
        self.data_dict_base = {"src_id": 111, "group": "tb"}
        self.file_path = "./data/vertical_srcid_to_group_dict.txt"

class VerticalCompanyFreqDict(CommonDictFile):
    """
    VerticalCompanyFreqDict
    """
    def __init__(self):
        col_name_list = ["group", "userid", "company", "freq_time_interval", "need_same_company_freq"]
        self.file_init_string = ""
        super(VerticalCompanyFreqDict, self).__init__(col_name_list)
        self.data_dict_base = {"group": "tb", "userid": 111, "company": "alibaba", \
                    "freq_time_interval": 86400, "need_same_company_freq": False}
        self.file_path = "./data/vertical_company_freq_dict.txt"

class VerticalUserListFreqDict(CommonDictFile):
    """
    VerticalUserListFreqDict
    """
    def __init__(self):
        col_name_list = ["group", "company", "userid_list"]
        self.file_init_string = ""
        super(VerticalUserListFreqDict, self).__init__(col_name_list)
        self.data_dict_base = {"group": "tb", "company": "alibaba", "userid_list": "[\t111\t]"}
        self.file_path = "./data/vertical_user_list_freq_dict.txt"
