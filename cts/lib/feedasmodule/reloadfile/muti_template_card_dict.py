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
class DownloadTemplateAndroidFloatingCard(CommonDictFile):
    """ZhitouDeviceUrlDict""" 
    def __init__(self):
        col_name_list = ["idea_id", "floating_popularity_count", "floating_score"]
        self.file_init_string = ""
        super(DownloadTemplateAndroidFloatingCard, self).__init__(col_name_list)
        self.data_dict_base = {"idea_id":444, "floating_popularity_count":"200w下载", "floating_score":4.5}
        self.file_path = "./data/download_template_android_floating_card.txt"

class DownloadTemplateIOSFloatingCard(CommonDictFile):
    """ZhitouDeviceUrlDict""" 
    def __init__(self):
        col_name_list = ["idea_id", "floating_popularity_count", "floating_score", "floating_rank"]
        self.file_init_string = ""
        super(DownloadTemplateIOSFloatingCard, self).__init__(col_name_list)
        self.data_dict_base = {"idea_id":444, "floating_popularity_count":"200w下载", "floating_score":4.5, 
        "floating_rank":"fisrt"}
        self.file_path = "./data/download_template_ios_floating_card.txt"

class RetailersTemplateFloatingCard(CommonDictFile):
    """ZhitouDeviceUrlDict""" 
    def __init__(self):
        col_name_list = ["idea_id", "goods_title", "goods_pictures", "goods_tags", "goods_price", "goods_origin_price"]
        self.file_init_string = ""
        super(RetailersTemplateFloatingCard, self).__init__(col_name_list)
        self.data_dict_base = {"idea_id":444, "goods_title":"title", "goods_pictures":"abc.jpg", 
        "goods_tags":"ee#fff#jj", "goods_price":"20.00", "goods_origin_price":"50.00"}
        self.file_path = "./data/retailers_template_floating_card.txt"

class CommonTemplateFloatingCard(CommonDictFile):
    """ZhitouDeviceUrlDict""" 
    def __init__(self):
        col_name_list = ["idea_id", "content_type", "floating_title", "floating_icon"]
        self.file_init_string = ""
        super(CommonTemplateFloatingCard, self).__init__(col_name_list)
        self.data_dict_base = {"idea_id":444, "content_type":1, "floating_title":"title", "floating_icon":"www.jpg"}
        self.file_path = "./data/common_template_floating_card.txt"

class FloatingCardButtonText(CommonDictFile):
    """ZhitouDeviceUrlDict""" 
    def __init__(self):
        col_name_list = ["idea_id", "floating_button_text"]
        self.file_init_string = ""
        super(FloatingCardButtonText, self).__init__(col_name_list)
        self.data_dict_base = {"idea_id":444, "floating_button_text ":"click now"}
        self.file_path = "./data/floating_card_button_text.txt"
class NewCommonTemplateFloatingCard(CommonDictFile):
    """ZhitouDeviceUrlDict""" 
    def __init__(self):
        col_name_list = ["idea_id", "content_type", "floating_title", "floating_icon", "floating_subtitle"]
        self.file_init_string = ""
        super(NewCommonTemplateFloatingCard, self).__init__(col_name_list)
        self.data_dict_base = {"idea_id":444, "content_type":1, "floating_title":"title", "floating_icon":"www.jpg", 
        "floating_subtitle":"subtitle"}
        self.file_path = "./data/new_common_template_floating_card.txt"
