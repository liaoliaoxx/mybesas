"""
@author:fengxin05
@copyright:Baidu Inc
@date:2019-11
"""

from lib.feedasmodule.feedas_common import CommonDictFile
import sys

class TuMappingDict(CommonDictFile):
    """
    mapping from tu to bes_tu_assemble
    """
    def __init__(self):
        col_name_list = ["tu", "mapping_tu"]
        self.file_init_string = ""
        super(TuMappingDict, self).__init__(col_name_list)
        self.data_dict_base = {"tu":"123", "mapping_tu":"1"}
        self.file_path = "./data/tu_mapping_dict.txt"

class TuMappingLevelDict(CommonDictFile):
    """
    mapping from tu to bes_tu_assemble
    """
    def __init__(self):
        col_name_list = ["tu", "mapping_tu", "level", "next_tu"]
        self.file_init_string = ""
        super(TuMappingLevelDict, self).__init__(col_name_list)
        self.data_dict_base = {"tu":"123", "mapping_tu":"1", "level":1, "next_tu":"1"}
        self.file_path = "./data/tu_mapping_level_dict.txt"

class TuMappingLevelDictNew(CommonDictFile):
    """
    mapping from tu to group_tu
    """
    def __init__(self):
        col_name_list = ["tu", "group_tu", "group_ratio"]
        self.file_init_string = ""
        super(TuMappingLevelDictNew, self).__init__(col_name_list)
        self.data_dict_base = {"tu":"123", "group_tu":"123,456", "group_ratio":"1.0,1.0"}
        self.file_path = "./data/tu_mapping_level_new_dict.txt"

class DeviceIdBlacklist(CommonDictFile):
    """
    device id black list
    """
    def __init__(self):
        col_name_list = ["device_id"]
        self.file_init_string = ""
        super(DeviceIdBlacklist, self).__init__(col_name_list)
        self.data_dict_base = {"device_id":"123"}
        self.file_path = "./data/device_id_blacklist_dict.txt"

class TuKeyTtlList(CommonDictFile):
    """
    tu key ttl list
    """
    def __init__(self):
        col_name_list = ["tu", "key_ttl", "empty_ttl"]
        self.file_init_string = ""
        super(TuKeyTtlList, self).__init__(col_name_list)
        self.data_dict_base = {"tu":"123", "key_ttl":900, "empty_ttl":60}
        self.file_path = "./data/tu_key_ttl_list.txt"

class EmptyCacheTuBlacklist(CommonDictFile):
    """
    empty cache tu black list
    """
    def __init__(self):
        col_name_list = ["tu"]
        self.file_init_string = ""
        super(EmptyCacheTuBlacklist, self).__init__(col_name_list)
        self.data_dict_base = {"tu":"123"}
        self.file_path = "./data/empty_cache_tu_black_list.txt"
