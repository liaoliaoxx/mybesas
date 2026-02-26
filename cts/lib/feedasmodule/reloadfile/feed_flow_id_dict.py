#!/usr/bin/env python
# -*- coding:gbk -*-
#feed_flow_id_dict

"""
@author:zhangyule01
@copyright:Baidu Inc
@date:
@Desc: feed_flow_id_dict
@ChangeLog:
"""
from lib.feedasmodule.feedas_common import CommonDictFile
import sys


class FeedFlowIdDict(CommonDictFile):
    """feed_flow_id_dict"""
    def __init__(self):
        col_name_list =["cmatch", "flow_id"]
        self.file_init_string = ""
        super(FeedFlowIdDict, self).__init__(col_name_list)
        self.data_dict_base = {"cmatch": 1, "flow_id": 111}
        self.file_path = "./data/feed_flow_id_dict.txt"

class FeedUserLevelDict(CommonDictFile):
    """feed_flow_id_dict"""
    def __init__(self):
        col_name_list =["user_id", "user_level"]
        self.file_init_string = ""
        super(FeedUserLevelDict, self).__init__(col_name_list)
        self.data_dict_base = {"user_id": 1, "user_level": 111}
        self.file_path = "./data/feed_user_level_dict.txt"

class TransTypeTagDict(CommonDictFile):
    """transtype tag dict """
    def __init__(self):
        col_name_list = ['trans_type', 'tag']
        self.file_init_string = ""
        super(TransTypeTagDict, self).__init__(col_name_list)
        self.data_dict_base = {"trans_type": 4, "tag": 1}
        self.file_path = "./data/transtype_tag_dict.txt"

class LevelTransTypeTagDict(CommonDictFile):
    """level transtype tag dict """
    def __init__(self):
        col_name_list = ['level', 'level_tag', 'trans_type', 'tag']
        self.file_init_string = ""
        super(LevelTransTypeTagDict, self).__init__(col_name_list)
        self.data_dict_base = {"level": '1234', "level_tag": "1", 'trans_type': "0", 'tag': "1"}
        self.file_path = "./data/level_transtype_tag_dict.txt"

class DeepLevelTransTypeTagDict(CommonDictFile):
    """level transtype tag dict """
    def __init__(self):
        col_name_list = ['level', 'level_tag', 'deep_trans_type', 'tag']
        self.file_init_string = ""
        super(DeepLevelTransTypeTagDict, self).__init__(col_name_list)
        self.data_dict_base = {"level": '1234', "level_tag": "1", 'deep_trans_type': "0", 'tag': "1"}
        self.file_path = "./data/deep_level_transtype_tag_dict.txt"

class RetentionUseridDeepTranstypeTagDict(CommonDictFile):
    """retention userid deeptranstype tag dict """
    def __init__(self):
        col_name_list = ['user_id', 'deep_trans_type']
        self.file_init_string = ""
        super(RetentionUseridDeepTranstypeTagDict, self).__init__(col_name_list)
        self.data_dict_base = {"user_id": '1234', 'deep_trans_type': "0"}
        self.file_path = "./data/retention_userid_deeptranstype_tag_dict.txt"
        
class TransTypeFlowTagDict(CommonDictFile):
    """transtype flow tag dict """
    def __init__(self):
        col_name_list = ['cmatch', 'app_sid', 'tu', 'trans_type', 'tag']
        self.file_init_string = ""
        super(TransTypeFlowTagDict, self).__init__(col_name_list)
        self.data_dict_base = {"cmatch": 1, "app_sid": "1", "tu": "1", 'trans_type': "0", 'tag': "1"}
        self.file_path = "./data/transtype_flow_tag_dict.txt"

class FeedbesremaindeeproiqUseridDict(CommonDictFile):
    """bes remain deeproiq userid dict """
    def __init__(self):
        col_name_list = ['userid', 'deep_trans_type', 'remain_deep_trans_type']
        self.file_init_string = ""
        super(FeedbesremaindeeproiqUseridDict, self).__init__(col_name_list)
        self.data_dict_base = {"userid": '1234', 'deep_trans_type': "0", 'remain_deep_trans_type': "30"}
        self.file_path = "./data/bes_remaindeeproiq_userid_dict.txt"

class TuTradeDict(CommonDictFile):
    """ tu trade dict """
    def __init__(self):
        col_name_list = ['tu', 'trade']
        self.file_init_string = ""
        super(TuTradeDict, self).__init__(col_name_list)
        self.data_dict_base = {"tu": "1234", "trade": "456"}
        self.file_path = "./data/tu_trade_dict.txt"

class TuSceneTagsDict(CommonDictFile):
    """ tu scene tags dict """
    def __init__(self):
        col_name_list = ['tu', 'app_name', 'ud_trade', 'scene_tag1', 'scene_tag2', 'scene_tag3', 'scene_tag4']
        self.file_init_string = ""
        super(TuSceneTagsDict, self).__init__(col_name_list)
        self.data_dict_base = {"tu": "1234", "app_name": "name", 'ud_trade': 'trade1', \
                'scene_tag1': 'tag1', 'scene_tag2': 'tag2', 'scene_tag3': 'tag3', 'scene_tag4': 'tag4'}
        self.file_path = "./data/tu_scene_tags_dict.txt"


class TuInfoDict(CommonDictFile):
    """ tu info tags dict """
    def __init__(self):
        col_name_list = ['tu', 'material_type', 'inventory_type', 'style_type']
        self.file_init_string = ""
        super(TuInfoDict, self).__init__(col_name_list)
        self.data_dict_base = {"tu": "1234", "app_name": "name", 'ud_trade': 'trade1', \
                'scene_tag1': 'tag1', 'scene_tag2': 'tag2', 'scene_tag3': 'tag3', 'scene_tag4': 'tag4'}
        self.file_path = "./data/tu_info_dict.txt"


class AppInfoDict(CommonDictFile):
    """ app info tags dict """
    def __init__(self):
        col_name_list = ['appsid', 'daus']
        self.file_init_string = ""
        super(AppInfoDict, self).__init__(col_name_list)
        self.data_dict_base = {"appsid": "ab137dec", "daus": "100_10_10_1"}
        self.file_path = "./data/app_info_dict.txt"

class FakeTransTypeDict(CommonDictFile):
    """ fake trans type dict"""
    def __init__(self):
        col_name_list = ["cmatch", "trans_type", "fake_transtype"]
        self.file_init_string = ""
        super(FakeTransTypeDict, self).__init__(col_name_list)
        self.data_dict_base = {"cmatch": 700, "trans_type": 10, "fake_transtype": 4}
        self.file_path = "./data/fake_transtype_dict.txt"

class IdeaImageTagDict(CommonDictFile):
    """ Idea image tag dict """
    def __init__(self):
        col_name_list = ["idea_id", "img_tag", "img_category"]
        self.file_init_string = ""
        super(IdeaImageTagDict, self).__init__(col_name_list)
        self.data_dict_base = {"idea_id": 1, "img_tag": "X", "img_category": "Y"}
        self.file_path = "./data/idea_image_tag_dict.txt"
