"""
@author:mengxianggen
@copyright:Baidu Inc
@date:2021-02
"""
from lib.feedasmodule.feedas_common import CommonDictFile
import sys

class BesNewstyleMtWhitelistDict(CommonDictFile):
    """
    bes_newstyle_mt_whitelist_dict
    """
    def __init__(self):
        col_name_list = ["src_id", "tu", "mt_id", "truncate_num", "newstyle_mt_list"]
        self.file_init_string = ""
        super(BesNewstyleMtWhitelistDict, self).__init__(col_name_list)
        self.data_dict_base = {"src_id":1288, "tu":"*", "mt_id":16515,\
                                "truncate_num":1, "newstyle_mt_list":"[\t16578\t]"}
        self.file_path = "./data/bes_newstyle_mt_whitelist_dict.txt"