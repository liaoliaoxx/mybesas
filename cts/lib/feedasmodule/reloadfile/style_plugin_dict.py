#!/usr/bin/env python
# -*- coding:gbk -*-
#style_plugin_dict

"""
@author:zhangshijing01
@copyright:Baidu Inc
@date:
@Desc: style_plugin_dict
@ChangeLog:
"""
from lib.feedasmodule.feedas_common import CommonDictFile
import sys

class JimuyuUrlGeneralReplaceDict(CommonDictFile):
    """jimuyu_url_general_replace_dict"""
    def __init__(self):
        col_name_list =["ori_url", "replace_url", "start_time", "end_time", "strategy_id"]
        self.file_init_string = ""
        super(JimuyuUrlGeneralReplaceDict, self).__init__(col_name_list)
        self.data_dict_base = {"ori_url":"www.baidu.com", "replace_url":"www.baidu1.com",
                "start_time":0, "end_time":0, "strategy_id":0}
        self.file_path = "./data/jimuyu_url_general_replace_dict.txt"

class JzDynamicHostFile(CommonDictFile):
    """jz_dynamic_host_file"""
    def __init__(self):
        col_name_list =["orihost", "pid", "backuphost"]
        self.file_init_string = ""
        super(JzDynamicHostFile, self).__init__(col_name_list)
        self.data_dict_base = {"orihost":"ym.wejianzhan.com", "pid":1, "backuphost":"ymwjz.baidu.com"}
        self.file_path = "./data/jz_dynamic_host_file.txt"

class PicColorOnlyBwSwitchDict(CommonDictFile):
    """pic_color_only_bw_switch_dict"""
    def __init__(self):
        col_name_list =["switch"]
        self.file_init_string = ""
        super(PicColorOnlyBwSwitchDict, self).__init__(col_name_list)
        self.data_dict_base = {"switch":0}
        self.file_path = "./data/pic_color_only_bw_switch_dict.txt"

class PcBesGifPicDict(CommonDictFile):
    """pc_bes_gif_pic_dict"""
    def __init__(self):
        col_name_list =["ideaid", "url"]
        self.file_init_string = ""
        super(PcBesGifPicDict, self).__init__(col_name_list)
        self.data_dict_base = {"idead":123456, "url":"www.baidu.com"}
        self.file_path = "./data/pc_bes_gif_pic_dict.txt"

class BesRemarketAppsidToAdcpmDict(CommonDictFile):
    """ bes_remarket_appsid_to_adcpm_dict """
    def __init__(self):
        col_name_list =["appsid", "adcpm"]
        self.file_init_string = ""
        super(BesRemarketAppsidToAdcpmDict, self).__init__(col_name_list)
        self.data_dict_base = {"appsid": "test_appsid", "adcpm":"20000000"}
        self.file_path = "./data/bes_remarket_appsid_to_adcpm_dict.txt"

class ExciteVideoTaskTimeDict(CommonDictFile):
    """ excite_video_task_time_dict """
    def __init__(self):
        col_name_list =["bucket_id", "task_duration"]
        self.file_init_string = ""
        super(ExciteVideoTaskTimeDict, self).__init__(col_name_list)
        self.data_dict_base = {"bucket_id": "0", "task_duration":"10"}
        self.file_path = "./data/excite_video_task_time_dict.txt"

class NovelIntervalStrategyDict(CommonDictFile):
    """ novel_interval_strategy_dict """
    def __init__(self):
        col_name_list =["src_id", "strategy_key", "interval"]
        self.file_init_string = ""
        super(NovelIntervalStrategyDict, self).__init__(col_name_list)
        self.data_dict_base = {"src_id": "720", "strategy_key": "0", "interval": "99"}
        self.file_path = "./data/novel_interval_strategy_dict.txt"

class NovelIntervalQlearningDict(CommonDictFile):
    """ novel_interval_qlearning_dict """
    def __init__(self):
        col_name_list =["src_id", "strategy_key", "interval"]
        self.file_init_string = ""
        super(NovelIntervalQlearningDict, self).__init__(col_name_list)
        self.data_dict_base = {"src_id": "720", "strategy_key": "1#1#1#0#1", "interval": "99"}
        self.file_path = "./data/novel_interval_qlearning_dict.txt"
