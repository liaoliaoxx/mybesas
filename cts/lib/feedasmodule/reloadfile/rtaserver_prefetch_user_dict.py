#!/usr/bin/env python
# -*- coding:gbk -*-

from lib.feedasmodule.feedas_common import CommonDictFile
import sys

class RtaUserInterDict(CommonDictFile):
    """feed_rta_user_info_dict"""
    def __init__(self):
        col_name_list = ["token", "api_url", "timeout", "discard",
                "rta_ids", "rta_qps_prob", "rta_cache_time", "need_device_brand_id",
                "need_os_major_version", "need_cuid", "need_union_id", "rta_custom_token",
                "is_alipay_request", "need_timestamp", "need_pre_fetch"]
        self.file_init_string = ""
        super(RtaUserInterDict, self).__init__(col_name_list)
        self.data_dict_base = {}
        self.file_path = "./data/feed_rta_user_info_dict.txt"

    def toString(self):
        """
        [OUTER API]将文件内容转换成字符串输出
        @return: 文件内容字符串
        @rtype: string
        """
        str_content = ""
        for row in self.data_dict_list:
            for i in range(self.col_count):
                val = row[self.col_name_list[i]]
                if type(val) == list:
                    str_content += '[' + self.divideFlag
                    for j in val:
                        str_content += str(j) + self.divideFlag
                    str_content += ']'
                else:
                    str_content += str(row[self.col_name_list[i]])
                if i != self.col_count - 1:
                    str_content += self.divideFlag
            str_content += "\n"

        if not self.file_error_string == "":
            str_content += self.file_error_string.rstrip()
            str_content += "\n"
        return str_content

class RtaUserCmatchAppsidBlackList(CommonDictFile):
    """ rta user blacklist """
    def __init__(self):
        col_name_list = ["api_url", "cmatch", "appsid"]
        self.file_init_string = ""
        super(RtaUserCmatchAppsidBlackList, self).__init__(col_name_list)
        self.data_dict_base = {}
        self.file_path = "./data/rta_user_cmatch_appsid_blacklist.txt"

class RtaUserQpsLimit(CommonDictFile):
    """ rta user qps limit """
    def __init__(self):
        col_name_list = ["api_url", "request_probs"]
        self.file_init_string = ""
        super(RtaUserQpsLimit, self).__init__(col_name_list)
        self.data_dict_base = {}
        self.file_path = "./data/rta_user_qps_limit_dict.txt"

class RtaUserAppDict(CommonDictFile):
    """ rta user app dict """
    def __init__(self):
        col_name_list = ["api_url", "appbit", "app_type"]
        self.file_init_string = ""
        super(RtaUserAppDict, self).__init__(col_name_list)
        self.data_dict_base = {}
        self.file_path = "./data/rta_user_app_dict.txt"

class BesPrefetchUserTokensDict(CommonDictFile):
    """bes_prefetch_user_tokens_dict"""
    def __init__(self):
        col_name_list = ["key", "tokens"]
        self.file_init_string = ""
        super(BesPrefetchUserTokensDict, self).__init__(col_name_list)
        self.data_dict_base = {}
        self.file_path = "./data/bes_prefetch_user_tokens_dict.txt"

class BesPrefetchUsersDict(CommonDictFile):
    """bes_prefetch_users_dict"""
    def __init__(self):
        col_name_list = ["token", "api_url", "request_timeout", "cache_time",
                "rta_ids", "need_cuid", "need_device_brand_id",
                "need_os_major_version", "rta_customer_token", "is_alipay_request"]
        self.file_init_string = ""
        super(BesPrefetchUsersDict, self).__init__(col_name_list)
        self.data_dict_base = {}
        self.file_path = "./data/bes_prefetch_users_dict.txt"

    def toString(self):
        """
        [OUTER API]将文件内容转换成字符串输出
        @return: 文件内容字符串
        @rtype: string
        """
        str_content = ""
        for row in self.data_dict_list:
            for i in range(self.col_count):
                val = row[self.col_name_list[i]]
                if type(val) == list:
                    str_content += '[' + self.divideFlag
                    for j in val:
                        str_content += str(j) + self.divideFlag
                    str_content += ']'
                else:
                    str_content += str(row[self.col_name_list[i]])
                if i != self.col_count - 1:
                    str_content += self.divideFlag
            str_content += "\n"

        if not self.file_error_string == "":
            str_content += self.file_error_string.rstrip()
            str_content += "\n"
        return str_content
