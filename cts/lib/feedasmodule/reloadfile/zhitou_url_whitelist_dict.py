# -*- coding:gbk -*-
# device_brand_format_dict
"""
@author:wangjingwen02
@copyright:Baidu Inc
@date:
@Desc: zhitou_url_whitelist_dict
@ChangeLog:
"""
from lib.feedasmodule.feedas_common import CommonDictFile
import sys
class ZhitouUrlWhitelistDict(CommonDictFile):
    """ZhitouUrlWhitelistDict""" 
    def __init__(self):
        col_name_list = ["user_id", "url_prefix", "apk_name"]
        self.file_init_string = ""
        super(ZhitouUrlWhitelistDict, self).__init__(col_name_list)
        self.data_dict_base = {"user_id":29331133, 
            "url_prefix":"appmarket://details?id=", 
            "apk_name":"com.searchbox.baidu"}
        self.file_path = "./data/zhitou_url_whitelist_dict.txt"
