"""
@author:fengxin05
@copyright:Baidu Inc
@date:2019-11
"""

from lib.feedasmodule.feedas_common import CommonDictFile
import sys

class BesTuGroupDict(CommonDictFile):
    """
    mapping from tu to tu group
    """
    def __init__(self):
        col_name_list = ["tu", "tu_group"]
        self.file_init_string = ""
        super(BesTuGroupDict, self).__init__(col_name_list)
        self.data_dict_base = {"tu":"123", "tu_group":"456"}
        self.file_path = "./data/bes_tu_group_dict.txt"
