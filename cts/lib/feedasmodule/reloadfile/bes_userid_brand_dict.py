"""
@author:wangwenjing05
@copyright:Baidu Inc
@date:2024-05
"""
from lib.feedasmodule.feedas_common import CommonDictFile
import sys

class BesUseridBrandDict(CommonDictFile):
    """
    bes_userid_brand_dict
    """
    def __init__(self):
        col_name_list = ["user_id", "brand"]
        self.file_init_string = ""
        super(BesUseridBrandDict, self).__init__(col_name_list)
        self.file_path = "./data/bes_userid_brand_dict.txt"
