"""
 * @file unit_end_frame_dict.py
 * @author zhijun(zhijun@baidu.com)
 * @date 2020/05/26 11:12:48
 * @brief 
"""
from lib.feedasmodule.feedas_common import CommonDictFile
import sys
class UnitEndFrameDict(CommonDictFile):
    """unit_end_frame_dict""" 
    def __init__(self):
        col_name_list = ["plan_id", "unit_id", "end_frame"]
        self.file_init_string = ""
        super(UnitEndFrameDict, self).__init__(col_name_list)
        self.data_dict_base = {"plan_id":126953389, "unit_id":4785687733, "end_frame":"https://www.baidu.com"}
        self.file_path ="./data/unit_end_frame_dict.txt"