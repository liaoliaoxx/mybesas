#! /usr/bin/env python
# -*- coding:utf8 -*-
#########################################################################
#
# Copyright (c) 2020 Baidu.com, Inc. All Rights Reserved
#
#########################################################################
# Date: 2021-01-22 15:53:20
# User: huangyan14

"""
PA 基础数据构造, 包括:
    # 基础商品信息
    # 基础mt_content
    # feedproxy 返回基础广告信息
"""
import json


def base_adrest_product_meta():
    """
    get base adrest product meta
    """
    return {
        "fields": [
            {
                "text": {
                    "key": "target_url",
                    "value": "http.vip.abc.com"
                }
            },
            {
                "text": {
                    "key": "brand",
                    "value": "vip"
                }
            },
            {
                "text": {
                    "key": "name",
                    "value": "qunzi"
                }
            },
            {
                "image": {
                    "key": "image",
                    "value": "www.image.com/1"
                }
            },
            {
                "text": {
                    "key": "outerID",
                    "value": "pid1"
                }
            }
        ]
    }


def base_mt_content():
    """
    get base mt content
    """
    return {
        "fields": [
            {
                "text": {
                    "key": "brand",
                    "value": "${brand}"
                }
            },
            {
                "image": {
                    "key": "imgUrl",
                    "value": "${image}"
                }
            },
            {
                "text": {
                    "key": "title",
                    "value": "buy ${name} in ${brand}"
                }
            },
            {
                "url": {
                    "key": "targetUrl",
                    "value": "${target_url}?UNIT={{UNIT_ID}}&pid={{PRODUCT_ID}}"
                }
            },
            {
                "url": {
                    "key": "naUrl",
                    "value": "www.dlink.com?src=${target_url}"
                }
            },
            {
                "text": {
                    "key": "userPortrait",
                    "value": "test_user_portrait"
                }
            },
            {
                "text": {
                    "key": "siteid",
                    "value": "51109290"
                }
            },
            {
                "text": {
                    "key": "sjhAppid",
                    "value": "5"
                }
            },
            {
                "url": {
                    "key": "exposureUrl",
                    "value": "www.baidu.com"
                }
            },
            {
                "url": {
                    "key": "monitorUrl",
                    "value": "www.baidu.com"
                }
            },
        ]
    }


def base_proxy_ad_response(mt_content, pa_mt_id=503, mt_id=3176):
    """
    get base proxy ad response
    """
    return {
        "user_id": 123,
        "plan_id": 456,
        "unit_id": 789,
        "winfo_id": 62331922972,
        "idea_id": 61720239872,
        "match_type": 1, # MATCH_TYPE_QUERY
        "word_type": 2, # USER_ADDED_KEYWORD
        "bid": 5952,
        "ad_type": 1001, # PRODUCT_CREATIVE
        "title": "test_title",
        "desc": "vip",
        "show_url": "",
        "target_url": "",
        "mt_id": mt_id,
        "mt_json": json.dumps(mt_content),
        "budget_pool": 187, # BUDGET_POOL_FEED
        "budget_control_type": 1,
        "cyc_time": [],
        "pa_mt_id": pa_mt_id,
        "product_set_id": 931,
        "product_list": [1234567, 1234568, 1234569],
        "dxd_ori_product_id": "",
        "predict_q_value": 100,
        "ocpc_bid": 0,
        "ocpc_level": 0,
        "trans_type": 0,
        "trans_form": 0,
        "bid_type": 1, # CPC
        "general_trans_info": {
            "idea_open_flag": 0,
            "add_time": ""
        },
        "is_pa_refactor": 1,
        "is_store_refactor": 0,
        "pa_store_info": {
            "trigger_channel": "KT_TRIGGER",
            "pricing_model": "CPC",
            "is_feedas_ocpc": 1,
            "is_conf_ocpc": 0,
            "pa_idea_info": {
                "product_info": [
                    {"third_category_sign":1},
                    {"third_category_sign":2},
                    {"third_category_sign":3}
                ],
                "min_product_num": 1,
                "max_product_num": 3
            },
            "pa_bs_info": {
                "trigger_feature": {
                    "id": 1830940940,
                    "sign": 6716933251195689398,
                    "weight":10,
                    "content":"test word"
                },
                "use_dync_title": 0,
                "is_vvth_v2_adv": 0
            }
        }
    }


def base_prog_element_all():
    """
    提供程序化创意所有元素类型
    """
    return {
        "element_item": [
            {
                "element_id": 1,
                "etype": 1,
                "content": ["baidu_is_good_2"],
                "element_sign": 3440505117198158967, # 相当于是 word_sign(baidu_is_good_2), 参考feedbs/table/udf
                "pics_sign": ["pics_sign_title"],
                "pic_csid": ["pic_csid_title"]
            },
            {
                "element_id": 2,
                "etype": 2,
                "content": ["http://demo_prod_pic_0.jpg"],
                "element_sign": 91002,
                "pics_sign": ["pics_sign_image_0"],
                "pic_csid": ["pic_csid_image_0"]
            },
            {
                "element_id": 3,
                "etype": 3,
                "content": ["http://demo_prod_pic_00.jpg"],
                "element_sign": 91003,
                "pics_sign": ["pics_sign_image_00"],
                "pic_csid": ["pic_csid_image_00"]
            },
            {
                "element_id": 4,
                "etype": 4,
                "content": [
                    "http://demo_prod_pic_1.jpg", "http://demo_prod_pic_2.jpg", "http://demo_prod_pic_3.jpg"],
                "element_sign": 91004,
                "pics_sign": ["pics_sign_image_1", "pics_sign_image_2", "pics_sign_image_3"],
                "pic_csid": ["pic_csid_image_1", "pic_csid_image_2", "pic_csid_image_3"]
            },
            {
                "element_id": 5,
                "etype": 5,
                "content": ["http://video_h_1.mp4", "888",
                    "http://demo_prod_pic_4.jpg", "10000"],
                "element_sign": 91005,
                "pics_sign": ["pics_sign_image_4"],
                "pic_csid": ["pic_csid_image_4"]
            },
            {
                "element_id": 6,
                "etype": 6,
                "content": ["http://video_v_1.mp4", "999",
                        "vertical_poster", "10000"],
                "element_sign": 91006,
                "pics_sign": ["pics_sign_image_5"],
                "pic_csid": ["pic_csid_image_5"]
            }
        ]
    }
