#!/usr/bin/env python
# -*- coding:gbk -*-
#coec_unitid_cvr_dict
"""
@author:wangwenjing05
@copyright:Baidu Inc
@date:
@Desc: VideoMmdictDict
@ChangeLog:
"""
from lib.feedasmodule.feedas_common import CommonDictFile
import sys
class VideoMmdictDict(CommonDictFile):
    """VideoMmdictDict"""
    def __init__(self):
        #col_name_list = ["apkname", "appid"]
        col_name_list = ["id", "s_mmdict", "m_mmdict", "l_mmdict"]
        self.file_init_string = ""
        super(VideoMmdictDict, self).__init__(col_name_list)
        self.data_dict_base = {"id": "http://fc-video.cdn.bcebos.com/18cd76f86574e177343ea9882669f0a7.mp4",\
        "s_mmdict": "s_1_7469,s_2_5085,s_3_8112,s_4_1512", "m_mmdict":\
        "m_0_306,m_1_306_72,m_2_306_183,m_3_306_204,m_4_306_127",\
        "l_mmdict": "l_0_916,l_1_916_184,l_2_916_22,l_3_916_97,l_4_916_192"}
        self.file_path = "./data/bes_title_video_mmdict_dict.txt"



class VideoTagDict(CommonDictFile):
    """VideoTagDict"""
    def __init__(self):
        #col_name_list = ["apkname", "appid"]
        col_name_list = ["video_url", "vid_brightness", "vid_gender", "vid_age", "vid_format", "vid_price_advantage",\
        "vid_sell_point", "vid_introduction_method", "vid_ending", "vid_marketing"]
        self.file_init_string = ""
        super(VideoTagDict, self).__init__(col_name_list)
        self.data_dict_base = {'video_url': 'video_url_val', 'vid_price_advantage': 'vid_price_advantage_val',\
        'vid_ending':\
        'vid_ending_val', 'vid_brightness': 'vid_brightness_val', 'vid_gender':\
        'vid_gender_val', 'vid_introduction_method':\
        'vid_introduction_method_val', 'vid_sell_point': 'vid_sell_point_val',\
        'vid_format': 'vid_format_val', 'vid_marketing':\
        'vid_marketing_val', 'vid_age': 'vid_age_val'}
        self.file_path = "./data/bes_video2tag_dict.txt"

