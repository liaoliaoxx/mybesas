#!/usr/bin/env python
# -*- coding:gbk -*-

"""
@author:zhongxiaocheng
@copyright:Baidu Inc
@date:
@Desc: pa_dict
@ChangeLog:
"""

from lib.feedasmodule.feedas_common import CommonDictFile
import sys


class JdProxyFlowTypeDict(CommonDictFile):
    """JdProxyFlowTypeDict"""
    def __init__(self):
        col_name_list = ["flow_type", "jd_flow_type"]
        self.file_init_string = ""
        CommonDictFile.__init__(self, col_name_list)
        self.data_dict_base = {"flow_type":1, "jd_flow_type":1}
        self.file_path = "./data/jdproxy_flowtype_dict.tsv"

class ExrtRecOuterid(CommonDictFile):
    """ExrtRecOuterid"""
    def __init__(self):
        col_name_list = ["cust_id", "tag", "outerids"]
        self.file_init_string = ""
        CommonDictFile.__init__(self, col_name_list)
        self.data_dict_base = {"cust_id":"1", "tag":"1", "outerids":"[]", }
        self.file_path = "./data/exrt_rec_outerid.txt"

class ExrtRecAppid(CommonDictFile):
    """ExrtRecAppid"""
    def __init__(self):
        col_name_list = ["cust_id", "app_id"]
        self.file_init_string = ""
        CommonDictFile.__init__(self, col_name_list)
        self.data_dict_base = {"cust_id":"2", "app_id":"1"}
        self.file_path = "./data/exrt_rec_appid.txt"

class PaCityDict(CommonDictFile):
    """pa city dict"""
    def __init__(self):
        col_name_list = ["city_id", "province_id", "city_str"]
        self.file_init_string = ""
        CommonDictFile.__init__(self, col_name_list)
        self.data_dict_base = {"city_id": 0, "province_id": 0, "city_str": "city"}
        self.file_path = "./data/pa_city_dict.txt"

class PaDistrictDict(CommonDictFile):
    """pa district dict"""
    def __init__(self):
        col_name_list = ["district_id", "district_str"]
        self.file_init_string = ""
        CommonDictFile.__init__(self, col_name_list)
        self.data_dict_base = {"district_id": 0, "district_str": "district"}
        self.file_path = "./data/pa_district_dict.txt"

class PaRegionDict(CommonDictFile):
    """pa region dict"""
    def __init__(self):
        col_name_list = ["region_id", "region_str"]
        self.file_init_string = ""
        CommonDictFile.__init__(self, col_name_list)
        self.data_dict_base = {"region_id": 0, "region_str": "region"}
        self.file_path = "./data/pa_region_dict.txt"

class PaFieldCheckDict(CommonDictFile):
    """pa field check dict"""
    def __init__(self):
        col_name_list = ["user_id", "plan_id", "unit_id", "field_check"]
        self.file_init_string = ""
        CommonDictFile.__init__(self, col_name_list)
        self.data_dict_base = {"user_id":"111", "plan_id":"111", "unit_id":"111", "field_check":"[]"}
        self.file_path = "./data/pa_field_check_dict.txt"

class PaMtAutoConvertDict(CommonDictFile):
    """pa mt auto convert dict"""
    def __init__(self):
        col_name_list = ["cmatch", "ori_mt", "auto_mt", "trans_type"]
        self.file_init_string = ""
        CommonDictFile.__init__(self, col_name_list)
        self.data_dict_base = {"cmatch":"0", "ori_mt":"0", "auto_mt":"0", "trans_type":"0"}
        self.file_path = "./data/pa_mt_auto_convert.txt"

class PaMtTransMaterialDict(CommonDictFile):
    """pa mt trans material dict"""
    def __init__(self):
        col_name_list = ["trans_type", "fields"]
        self.file_init_string = ""
        CommonDictFile.__init__(self, col_name_list)
        self.data_dict_base = {"trans_type":"0", "fields":"[]"}
        self.file_path = "./data/pa_mt_trans_material_dict.txt"

class PaMtTransMaterialExDict(CommonDictFile):
    """pa mt trans material ex dict"""
    def __init__(self):
        col_name_list = ["dict_version", "trans_type", "templates"]
        self.file_init_string = ""
        CommonDictFile.__init__(self, col_name_list)
        self.data_dict_base = {"dict_version":"0", "trans_type":"0", "templates":"[]"}
        self.file_path = "./data/pa_mt_trans_material_dict.txt"

class PaImageDhashDict(CommonDictFile):
    """pa image dhash dict"""
    def __init__(self):
        col_name_list = ["url", "dhash1", "dhash2", "dhash3", "dhash4"]
        self.file_init_string = ""
        CommonDictFile.__init__(self, col_name_list)
        self.data_dict_base = {"url":"0", "dhash1":"0", "dhash2":"0", "dhash3":"0", "dhash4":"0"}
        self.file_path = "./data/pa_image_dhash_dict.txt"

class PaMultiProdOneImgWhiteDict(CommonDictFile):
    """
        PaMultiProdOneImgWhiteDict
    """
    def __init__(self):
        col_name_list = ["idea_id", "product_num", "user_defined_fields"]
        self.file_init_string = ""
        CommonDictFile.__init__(self, col_name_list)
        self.data_dict_base = {"idea_id":"12345", "product_num":"2", "user_defined_fields":"[]"}
        self.file_path = "./data/pa_multi_prod_one_img_white.txt"

class DpaLiveMtIdeaWhitelistDict(CommonDictFile):
    """
        DpaLiveMtIdeaWhitelistDict
    """
    def __init__(self):
        col_name_list =["idea_id", "src_id", "live_start_time", "live_end_time"]
        self.file_init_string = ""
        CommonDictFile.__init__(self, col_name_list)
        self.data_dict_base = {"idea_id":"12306", "src_id":"1092", "live_start_time":"100", "live_end_time":"110"}
        self.file_path = "./data/dpa_live_mt_idea_whitelist.txt"

class PaThreePictureOrderConf(CommonDictFile):
    """
        ThreePictureOrderConf
    """
    def __init__(self):
        col_name_list =["user_id", "plan_id", "unit_id", "image_order"]
        self.file_init_string = ""
        CommonDictFile.__init__(self, col_name_list)
        self.data_dict_base = {"user_id":"0", "plan_id":"0", "unit_id":"0", "image_order":"[]", }
        self.file_path = "./data/pa_three_picture_order_conf.txt"

class PaVideoCmatchDurationLimitDict(CommonDictFile):
    """
        VideoCmatchDurationLimitDict
    """
    def __init__(self):
        col_name_list =["cmatch", "max_duration", "max_capacity"]
        self.file_init_string = ""
        CommonDictFile.__init__(self, col_name_list)
        self.data_dict_base = {"cmatch":"0", "max_duration":"0", "max_capacity":"0"}
        self.file_path = "./data/pa_video_cmatch_duration_limit.txt"

class PaCmatchHuituPostfixDict(CommonDictFile):
    """
    PaCmatchHuituPostfixDict
    """
    def __init__(self):
        col_name_list =["cmatch", "postfix"]
        self.file_init_string = ""
        CommonDictFile.__init__(self, col_name_list)
        self.data_dict_base = {"cmatch":"545", "postfix":"gray"}
        self.file_path = "./data/pa_cmatch_huitu_postfix_dict.txt"

class PaProdFormalOptInfoDict(CommonDictFile):
    """
    PaProdFormalOptInfoDict
    """
    def __init__(self):
        col_name_list =["mt_id", "exp_id", "cmatch", "key", "opt_type", "opt_ratio", "opt_fields"]
        self.file_init_string = ""
        CommonDictFile.__init__(self, col_name_list)
        self.data_dict_base = {
                "mt_id":"503", "exp_id":"1", "cmatch":"545", "key":"title", "opt_type":"1",
                "opt_ratio":"0.5", "opt_fields":"[]"
            }
        self.file_path = "./data/pa_prod_formal_opt_info_dict.txt"

class PaTemplateReplaceUseridWhitelistDict(CommonDictFile):
    """
    PaTemplateReplaceUseridWhitelistDict
    """
    def __init__(self):
        col_name_list =["userid"]
        self.file_init_string = ""
        CommonDictFile.__init__(self, col_name_list)
        self.data_dict_base = {"userid":"0"}
        self.file_path = "./data/pa_template_replace_userid_whitelist_dict.txt"

class PaProdCateTitleTplDict(CommonDictFile):
    """
    PaProdCateTitleTplDict
    """
    def __init__(self):
        col_name_list =["dict_version", "category_sign", "sub_category_sign", "third_category_sign",
                "category", "sub_category", "third_category", "opt_title_items"]
        self.file_init_string = ""
        CommonDictFile.__init__(self, col_name_list)
        self.data_dict_base = {
                "dict_version":"0", "category_sign":"0", "sub_category_sign":"0", "third_category_sign":"0",
                "category":"-", "sub_category":"-", "third_category":"-", "opt_title_items":"[]"
            }
        self.file_path = "./data/pa_prod_cate_title_tpl.txt"

class PaProdCategoriesRewriteDict(CommonDictFile):
    """
    PaProdCategoriesRewriteDict
    """
    def __init__(self):
        col_name_list =[
                "dict_version", "category", "sub_category", "third_category", "rewrite_key", "rewrite_value"]
        self.file_init_string = ""
        CommonDictFile.__init__(self, col_name_list)
        self.data_dict_base = {
                "dict_version":"0",
                "category":"-", "sub_category":"-", "third_category":"-",
                "rewrite_key":"-", "rewrite_value":"-",
            }
        self.file_path = "./data/pa_prod_categories_rewrite_dict.txt"

class PaHuituIcTplDict(CommonDictFile):
    """
    PaHuituIcTplDict
    """
    def __init__(self):
        col_name_list =["version", "ideaid", "huitu_ic_tpls"]
        self.file_init_string = ""
        CommonDictFile.__init__(self, col_name_list)
        self.data_dict_base = {
                "version":"0",
                "ideaid":"12345",
                "huitu_ic_tpls":"[]"
            }
        self.file_path = "./data/pa_huitu_ic_tpl_dict.txt"

class PaCategoryFiterDict(CommonDictFile):
    """
    PaCategoryFiterDict
    """
    def __init__(self):
        col_name_list =[
                "cmatch", "adv_id", "category"]
        self.file_init_string = ""
        CommonDictFile.__init__(self, col_name_list)
        self.data_dict_base = {
                "cmatch":"672",
                "adv_id":"123", 
                "category":"-"
            }
        self.file_path = "./data/pa_category_fiter_dict.txt"
