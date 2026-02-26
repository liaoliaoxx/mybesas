"""
@author:mengxianggen
@copyright:Baidu Inc
@date:2021-02
"""
from lib.feedasmodule.feedas_common import CommonDictFile
import sys

class BesCallToActionButtonNameDict(CommonDictFile):
    """
    bes_call_to_action_button_name_dict
    """
    def __init__(self):
        col_name_list = ["type", "words"]
        self.file_init_string = ""
        super(BesCallToActionButtonNameDict, self).__init__(col_name_list)
        self.data_dict_base = {"src_id":0, "words":"[\tclick\t]"}
        self.file_path = "./data/bes_call_to_action_button_name_dict.txt"

class CallToActionButtonNameFixDict(CommonDictFile):
    """
    call_to_action_button_name_fix_dict
    """
    def __init__(self):
        col_name_list = ["customer_id", "user_id", "cmatch", "content"]
        self.file_init_string = ""
        super(CallToActionButtonNameFixDict, self).__init__(col_name_list)
        self.data_dict_base = {}
        self.file_path = "./data/call_to_action_button_name_fix_dict.txt"


class BesUserMtUrlDict(CommonDictFile):
    """
    bes_user_mt_url_dict
    """
    def __init__(self):
        col_name_list = ["user_id", "mt_name", "url_list"]
        self.file_init_string = ""
        super(BesUserMtUrlDict, self).__init__(col_name_list)
        self.data_dict_base = {}
        self.file_path = "./data/bes_user_mt_url_dict.txt"    