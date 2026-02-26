"""
@author:shiyifan01
@copyright:Baidu Inc
@date:2022-02
"""

from lib.feedasmodule.feedas_common import CommonDictFile
import sys

class CalAssistqScoreParamDict(CommonDictFile):
    """
    keys: mining_type, userid, planid, unitid, tu, app_sid, bes_level, srcid
    values: w_cpm_assistq, base_ratio
    """
    def __init__(self):
        col_name_list = ["mining_type", "userid", "planid", "unitid", "tu", "app_sid", "bes_level",\
            "srcid", "w_cpm_assistq", "base_ratio"]
        self.file_init_string = ""
        super(CalAssistqScoreParamDict, self).__init__(col_name_list)
        self.data_dict_base = {"mining_type":-1, "userid":0, "planid":0, "unitid":0, "tu":"*", \
            "app_sid":"*", "bes_level":-1, "srcid":"1251", "w_cpm_assistq":10.0, "base_ratio":0.0}
        self.file_path = "./data/cal_assistq_score_param_dict.txt"
