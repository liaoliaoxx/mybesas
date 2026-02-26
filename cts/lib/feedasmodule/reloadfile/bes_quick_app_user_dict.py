"""
@author:mengxianggen
@copyright:Baidu Inc
@date:2022-09
"""
from lib.feedasmodule.feedas_common import CommonDictFile
import sys

class BesQuickAppUserDict(CommonDictFile):
    """
    bes_quick_app_user_dict
    """
    def __init__(self):
        col_name_list = ["id_dim", "id_value"]
        self.file_init_string = ""
        super(BesQuickAppUserDict, self).__init__(col_name_list)
        self.file_path = "./data/bes_quick_app_user_dict.txt"