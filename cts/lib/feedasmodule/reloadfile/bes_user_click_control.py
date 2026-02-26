# -*- coding:gbk -*-
"""
@author:liuyakun01
@copyright:Baidu Inc
@date: 20211104
"""
from lib.feedasmodule.feedas_common import CommonDictFile
import sys
class BesUserClickControl(CommonDictFile):
    """bes_user_click_control"""
    def __init__(self):
        col_name_list =["device_id", "com_list"]
        self.file_init_string = ""
        super(BesUserClickControl, self).__init__(col_name_list)
        self.data_dict_base = {"device_id": "6437643543", "com_list": []}
        self.file_path = "./data/bes_user_click_control.txt"

class ClickControlCompanyUser(CommonDictFile):
    """click_control_company_user"""
    def __init__(self):
        col_name_list =["company", "user_id"]
        self.file_init_string = ""
        super(ClickControlCompanyUser, self).__init__(col_name_list)
        self.data_dict_base = {"company": "taobao", "user_id": []}
        self.file_path = "./data/click_control_company_user.txt"