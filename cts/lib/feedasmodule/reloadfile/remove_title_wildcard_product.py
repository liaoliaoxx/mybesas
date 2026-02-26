#!/usr/bin/env python
# -*- coding:gbk -*-
"""
@author:wangjiahao03
@copyright:Baidu Inc
@date:
@Desc: 
@ChangeLog:
"""
from lib.feedasmodule.feedas_common import CommonDictFile
import sys
class RemoveTitleWildcardProduct(CommonDictFile):
    """RemoveTitleWildcardProduct"""
    def __init__(self):
        col_name_list = ["app_sid", "tu"]
        self.file_init_string = ""
        super(RemoveTitleWildcardProduct, self).__init__(col_name_list)
        self.data_dict_base = {"app_sid":"fccc8378", "tu":"*"}
        self.file_path = "./data/remove_title_wildcard_product.txt"
