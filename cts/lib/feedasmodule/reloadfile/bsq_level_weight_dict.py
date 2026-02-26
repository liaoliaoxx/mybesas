"""
@author:liujianyu
@copyright:Baidu Inc
@date:2019-06-12
@Desc: bagging asq with bsq
@ChangeLog:
"""

from lib.feedasmodule.feedas_common import CommonDictFile
import sys

class BsqLevelWeightDict(CommonDictFile):
    """
    bagging asq with bsq
    """
    def __init__(self):
        col_name_list = ["search_level", "key", "alpha"]
        self.file_init_string = ""
        super(BsqLevelWeightDict, self).__init__(col_name_list)
        self.data_dict_base = {"search_level":"1", "key":"123_12345", "alpha": 0.3}
        self.file_path = "./data/bsq_level_weight_dict.txt"
