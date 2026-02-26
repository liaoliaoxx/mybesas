#! /usr/bin/env python
# -*- coding:utf8 -*-
#########################################################################
#
# Copyright (c) 2020 Baidu.com, Inc. All Rights Reserved
#
#########################################################################
# Date: 2022-10-17
# User: mengwenlin

"""
TestPaAppDownloadRectify
"""

import json
import copy

from lib.feedasmodule.feedas_import import *
from lib.feedasmodule import feedas_pa_base_data


class TestPaAppDownloadRectify(FeedAsCase):
    """
    TestPaAppDownloadRectify
    """
    OWNER = "mengwenlin"
    RESTART = True
    zhunru = []
    quick = []
    slow = ['ALL']
    ignorelist = []

    def setUp(self):
        """
        setUp
        """
        self.t.feedas.setGflag("enable_pa_pre_process", "yes")
        self.t.feedas.setGflag("enable_pastore_refactor", "yes")

        confdict = {
            "DYNC_pa_in_asp_response":"1",
            "DYNC_enable_pa_pre_process":"1",
            "DYNC_enable_pastore_refactor":"1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)

    def test_permission_hex(self):
        """
        test permission_hex in bes download adv
        """
        switches = {
            "DYNC_pa_enable_app_download_rectify": "1",
            "DYNC_bes_pack_src_adv_add_adv_cmatch_exp":"1", # temp fix
            "DYNC_bes_trans_permission_hex": "1"
        }
        self.t.feedas.setConfsValue("switches", **switches)

        mt_content = feedas_pa_base_data.base_mt_content()

        mt_content["app_url"] = "app_url_1"
        mt_content["app_name"] = "app_name_1"
        mt_content["apk_name"] = "apk_name_1"
        mt_content["app_id"] = "app_id_1"
        mt_content["url_type"] = "2"   # 1:None, 2:IOS, 3:Andoid
        mt_content["app_version"] = "1.1"
        mt_content["doc_id"] = "1.1.1"
        
        mt_content["developer_name"] = "sun_wu_kong"
        mt_content["has_permission"] = 1
        mt_content["privacy_url"] = "https://zhu_ba_jie.html"
        mt_content["score"] = 4.5
        mt_content["permission_hex"] = "abcdefg"

        one_ad = feedas_pa_base_data.base_proxy_ad_response(mt_content, pa_mt_id=511, mt_id=16512)
        new_ad = copy.deepcopy(one_ad)

        update = list()
        update.append(new_ad)

        feedproxydata = FeedAsFeedProxyStubData()
        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)

        prod_1_content = copy.deepcopy(feedas_pa_base_data.base_adrest_product_meta())
        prod_1_content["fields"][3]["image"]["value"] = "www.image.com/img_1.jpg"

        prod_2_content = copy.deepcopy(feedas_pa_base_data.base_adrest_product_meta())
        prod_2_content["fields"][3]["image"]["value"] = "www.image.com/img_2.jpg"

        prod_3_content = copy.deepcopy(feedas_pa_base_data.base_adrest_product_meta())
        prod_3_content["fields"][3]["image"]["value"] = "www.image.com/img_3.jpg"

        xbox_info = self.__gen_products_xbox_info(
                prod_1_content=prod_1_content,
                prod_2_content=prod_2_content,
                prod_3_content=prod_3_content)
        self.__set_xboxstub_mapperdata(xbox_info)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        # res = self.t.tester.getSrcResult(src_id=1092)
        # adv = res[0]
        # TODO: need fix
        # new_style = adv["new_style"]
        # idea16512 = new_style["idea16512"]

        # AssertTrue("abcdefg" == idea16512["permission_hex"])

        # exp_str = "got permission_hex[abcdefg] from mt_json"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # exp_str = "add download_permission_hex[abcdefg] to final field map."
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def __gen_products_xbox_info(self, **kwargs):
        """
        __gen_products_xbox_info
        """
        prod_1 = self.__gen_product_info(custom_content=kwargs.get("prod_1_content", None))
        prod_2 = self.__gen_product_info(custom_content=kwargs.get("prod_2_content", None))
        prod_3 = self.__gen_product_info(custom_content=kwargs.get("prod_3_content", None))

        xbox_info = list()
        xbox_info.append({"status":"1", "result_status": "0", "result": prod_3})
        xbox_info.append({"status":"1", "result_status": "0", "result": prod_1})
        xbox_info.append({"status":"1", "result_status": "0", "result": prod_2})
        return xbox_info

    def __gen_product_info(self, custom_content=None, **kwargs):
        """
        __gen_product_info
        """
        #print("custom_content: {}".format(custom_content))
        product_info = dict()
        product_info['field_metas'] = "{}"
        product_info['image_metas'] = "{}"
        product_info['flag'] = 1
        product_info['huitu_videos'] = "{}"

        if isinstance(custom_content, dict):
            content = custom_content
        else:
            content = feedas_pa_base_data.base_adrest_product_meta()

        product_info['content'] = json.dumps(content)
        return product_info

    def __set_xboxstub_mapperdata(self, xbox_info):
        """
        __set_xboxstub_mapperdata
        """
        mapperdata = FeedAsXboxStubData()
        mapperdata.setShantouAdrest_MapperData(len(xbox_info), xbox_info)
        self.t.xboxstub.setMapper(mapperdata)

