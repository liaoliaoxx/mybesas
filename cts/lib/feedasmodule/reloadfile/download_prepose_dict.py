# -*- coding:gbk -*-
# device_brand_format_dict
"""
@author:liqinglong
@copyright:Baidu Inc
@date:
@Desc: zhitou_device_url_dict
@ChangeLog:
"""
from lib.feedasmodule.feedas_common import CommonDictFile
import sys
class VideoDownloadPreposeInfo(CommonDictFile):
    """ZhitouDeviceUrlDict""" 
    def __init__(self):
        col_name_list = ["idea_id", "download_url", "apk_name"]
        self.file_init_string = ""
        super(VideoDownloadPreposeInfo, self).__init__(col_name_list)
        self.data_dict_base = {"idea_id":444, "download_url":"www.abc.com", "apk_name":"com.abc.abc"}
        self.file_path = "./data/video_download_prepose_info.txt"
