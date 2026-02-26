"""
@author:wangwenjing05
@copyright:Baidu Inc
@date:2023-09
"""
from lib.feedasmodule.feedas_common import CommonDictFile
import sys

class BesAdAppPairDict(CommonDictFile):
    """
    bes_quick_app_user_dict
    """
    def __init__(self):
        col_name_list = ["corr_type", "source_type", "appid", "is_shop", "trans_type", "deep_trans_type", "app_list"]
        self.file_init_string = ""
        super(BesAdAppPairDict, self).__init__(col_name_list)
        self.file_path = "./data/bes_ad_app_pair_dict.txt"
