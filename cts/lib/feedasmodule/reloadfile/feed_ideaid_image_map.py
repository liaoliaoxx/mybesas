#!/usr/bin/env python
# -*- coding:gbk -*-
#feed_ideaid_image_map

"""
@author:zhangfan28
@copyright:Baidu Inc
@date:
@Desc: feed_ideaid_image_map
@ChangeLog:
"""
from lib.feedasmodule.feedas_common import CommonDictFile
import sys

class feed_ideaid_image_map(CommonDictFile):
    """feed_ideaid_image_map"""
    def __init__(self):
        col_name_list =["idea_id", "images"]
        self.file_init_string = ""
        super(feed_ideaid_image_map, self).__init__(col_name_list)
        self.data_dict_base = {"idea_id":222, \
                "images":'{"pictures":[{"image":"http://replace1.jpg"},\
                {"image":"http://repalce2.jpg"},{"image":"http://replace3.jpg"}]}'}
        self.file_path = "./data/feed_ideaid_image_map.txt"


class feed_image_wildcard_map(CommonDictFile):
    """feed_image_wildcard_map"""
    def __init__(self):
        col_name_list =["idea_id", "c_pid", "images", "targeturl"]
        self.file_init_string = ""
        super(feed_image_wildcard_map, self).__init__(col_name_list)
        self.data_dict_base = {"idea_id":222, "c_pid": 1, \
                "images":'{"pictures":[{"image":"http://replace1.jpg"},\
                {"image":"http://repalce2.jpg"},{"image":"http://replace3.jpg"}]}',\
                "targeturl":""}
        self.file_path = "./data/feed_wildcard_image_map.txt"


class ImageFtrlModel(CommonDictFile):
    """image_ftrl_model"""
    def __init__(self):
        col_name_list =["attr_sign", "weight"]
        self.file_init_string = ""
        super(ImageFtrlModel, self).__init__(col_name_list)
        self.data_dict_base = {"attr_sign":111, "weight":0.1}
        self.file_path = "./data/imageq_ftrl_model.txt"


class CsidImageFeatureMap(CommonDictFile):
    """feed_csid_image_fea_map"""
    def __init__(self):
        col_name_list =["csid", "class4wtop1", "class4wtop2", "class4wtop3", "class970top1", \
                        "class970top2", "class970top3", "textscore", "tablescore", "screenscore", \
                        "cardscore", "boardscore", "digustscore", "qrscore", "purescore", \
                        "facenumber", "ocrratio", "ocrfilter", "aestheticscore", "sharpnessscore"]
        self.file_init_string = ""
        super(CsidImageFeatureMap, self).__init__(col_name_list)
        self.data_dict_base = {"csid":"123,456", "class4wtop1":"教育", "class4wtop2":"幼儿", \
                               "class4wtop3":"电脑", "class970top1":"幼儿教育", \
                               "class970top2":"幼师", "class970top3":"美女", "textscore":"5",\
                               "tablescore":"8", "screenscore":"1", "cardscore":"0", \
                               "boardscore":"2", "digustscore":"0", "qrscore":"0", "purescore":"0",\
                               "facenumber": "1", "ocrratio":"2", "ocrfilter":"1",\
                               "aestheticscore":"8", "sharpnessscore":"9"}
        self.file_path = "./data/csid_image_fea_map.txt"


class AndersenBlacklistDict(CommonDictFile):
    """feed_andersen_blacklist_dict"""
    def __init__(self):
        col_name_list =["blacklist_id", "id_type"]
        self.file_init_string = ""
        super(AndersenBlacklistDict, self).__init__(col_name_list)
        self.data_dict_base = {"blacklist_id":11111, "id_type":1}
        self.file_path = "./data/andersen_blacklist.txt"


class AndersenCsidBlacklistDict(CommonDictFile):
    """feed_andersen_csid_blacklist_dict"""
    def __init__(self):
        col_name_list =["userid", "csid"]
        self.file_init_string = ""
        super(AndersenCsidBlacklistDict, self).__init__(col_name_list)
        self.data_dict_base = {"userid":11111, "csid":"123,456"}
        self.file_path = "./data/andersen_csid_blacklist.txt"
