#!/usr/bin/env python
# -*- coding: gb18030 -*-
"""
@author: xiaenyong
@copyright: Baidu Inc
@date: 2022.11.02
"""
import time
import copy
import json
from lib.feedasmodule.feedas_import import FeedAsCase
from lib.feedasmodule.feedas_import import idea_ctrq
from lib.feedasmodule.feedas_import import FeedAsAdrestStubData
from lib.feedasmodule.feedas_xboxstub import FeedAsXboxStubData
from lib.feedasmodule.feedas_import import FeedAsFeedProxyStubData
from lib.feedasmodule.feedas_import import AssertTrue
from lib.feedasmodule.feedas_import import AssertFalse
from lib.feedasmodule.reloadfile.strategy_plugin_dict import TargetUrlReplaceLiveRoomDict
from lib.feedasmodule.reloadfile.duxiaodian_whitelist_dict import DuxiaodianWhitelistDict

def base_adrest_key_name():
    """
    key_name
    """
    return ["spuSpecificationUrl", "spuDetailUrl", "price", "image", "name", "value", "optimizer.couponsDesc", 
        "tags", "supportPayType"]

def base_adrest_value_index():
    """
    value index
    """
    return [0, 1, 2, 3, 4, 5, 6, 7, 8]

def base_adrest_values():
    """
    values
    """
    return ["http.vip.abc.com", "http.vip.abc.com", "1.8", "www.image.com/1", 
        "1111", "2.2", "coupons", "tag1;tag2;tag3", "1"]

class TestDuxiaodianPayTypeReplaceEShopType(FeedAsCase):
    """
     TestDuxiaodianPayTypeReplaceEShopType
    """
    OWNER = "xiaenyong"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = ['testDuxiaodianSkuNaurlFull', 'testDuxiaodianSkuNaurlHalf']

    def setUp(self):
        """公用配置等可在这里写"""
        confdict = {
            "src_id_0": 1092,
            "src_num":  1,
            "req_num_0":  3,
            "passport": 987654321,
            "general_trans_data": "{\"data_type\":\"feedas\",\"trans_info_list\":["
            "{\"key\":\"forum_id\",\"value\":\"3243258759843\"},"
            "{\"key\":\"forum_name\",\"value\":\"test1\"},"
            "{\"key\":\"forum_dir\",\"value\":\"test2\"},"
            "{\"key\":\"forum_second_dir\",\"value\":\"test21\"},"
            "{\"key\":\"page_name\", \"value\":\"FRS\"},"
            "{\"key\":\"thread_title\",\"value\":\"test4\"},"
            "{\"key\":\"forum_idfa\",\"value\":\"test5\"},"
            "{\"key\":\"eshop_type\",\"value\":\"10\"},"
            "{\"key\":\"product_ids\",\"value\":\"19595125,19595126,19595127\"}"
            "]}",
            "req_print": "wadptid:555555511118888;wuid:wiaui_1309841333_7833;\
                    wosid:1;wbwsver:IE_explorer;wosverwindows;wbwsid:800;\
                    wpt:2;cuid:2F5074F396154BFB7F54C4CBC83C0995|058759530640368",
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name="\
                "interact_with_xbox].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=1].stra_desc[name=data_prepare]"
                ".plugin_desc[plugin_name=process_xbox_before_predictor]"
                ".alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=1].stra_desc[name=data_prepare]"
                ".plugin_desc[plugin_name=set_status_before_predictor]"
                ".alive", 1)
        # for 16533
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=dedup].plugin_desc[plugin_name=dedup_proc].alive",
            0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=filter].plugin_desc[plugin_name=thr_filter].alive", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=filter].plugin_desc[plugin_name=blacklist_status_filter].alive", 0)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_status]"
            ".plugin_params.is_set_src_id_priority", 1)
        self.t.feedas.ModifyConfByCfmod("show_control_exp",
            "show_src_exp_conf[src_id=1092].exper[exper_id=0].truncate_num", 7)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "src_id_conf[src_id=1092].stra_desc[name=filter].plugin_desc[plugin_name=newstyle_mt_filter].alive",
            1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "src_id_conf[src_id=1092].stra_desc[name=truncate].plugin_desc[plugin_name=default_show_control].alive",
            "1")

        # set switches
        confdict = {
            "DYNC_add_eshop_type": "1",
            "DYNC_nad_enable_eshoptype": "1",
            "DYNC_add_ecom_store_type_to_k_field": "1",
            "DYNC_enable_duxiaodian_order_optimize": "1",
            "DYNC_feedproxy_switch": "1",
            "DYNC_use_adrest":"1",
            "DYNC_adrest_log":"1",
            "DYNC_parse_gs_feed_idsg": "1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)


    def testDuxiaodianSkuNaurlHalf(self):
        """ testDuxiaodianSkunaurlHalf """
        confdict = {
            "DYNC_enable_new_xbox_get_dxd_pay_type": "1",
            "DYNC_enable_dxd_pay_type_to_eshop_type": "1",
            "DYNC_bes_duxiaodian_dp_change":"1",
            "DYNC_add_bfid_and_bd_bxst_to_url":"1",
            "DYNC_enable_bd_vid_v2_update":"1",
            "DYNC_enable_bd_bxst_v2_update":"1",
            "DYNC_bes_duxiaodian_dp_change_sku":"1",
            "DYNC_bes_duxiaodian_dp_change_half_sku":"1",
            "DYNC_bes_duxiaodian_dp_use_eshoptype":"1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("parse_gs_feed_idsg", "yes")
        self.t.feedas.ModifyConfByCfmod("global_params", "duxiaodian_order_optimize_xboxname_new", \
                "shantou-paadrest-cdc-new")
        self.t.feedas.ModifyConfByCfmod("feed_src_info",
            "feed_src_conf[src_id=1092].as_truncate_num", 4)
        self.t.feedas.ModifyConfByCfmod("show_control_exp",
                "show_src_exp_conf[src_id=1092].exper[exper_id=0].newstyle_show_mt_list",
                "16533,16524,16525,16526")

        self.t.feedas.ModifyConfByCfmod("style_plugin",
                "style_stage_desc[stage_name=adv_mt_json_process].style_strategy_desc[strategy_name=url_process]."\
                "style_plugin_desc[plugin_name=change_bes_duxiaodian_naurl].alive", 1)

        # set feed adrest stub
        fadata = FeedAsAdrestStubData()
        adrest_item = {"nst_items":[{"json": "{\"schema\":\"baiduboxapp://swan/"\
                "SuACI7MrscN6xGYk4OzWySRREIGTChNV_dev25799/wjz/abc\", ""\"from\":\"5101\", "\
                "\"ext\": {\"clickid\": \"xxx\"}, \"pagePath\":\"wjz/bdxd/product_detail?spuId=19595125\" }"
                , "json_id": 12, "mt_id": 16533}]}
        adrest_items = [adrest_item, adrest_item, adrest_item, adrest_item]
        fadata.setAdRest(len(adrest_items), adrest_items)
        self.t.adreststub.setFBData(fadata)

        # set adv data
        add_time = "2022-11-25 10:00:00"
        feedbsdata = FeedAsFeedProxyStubData() 

        update = [{"idea_id": 11111, "unit_id": 12344, "plan_id": 44, "user_id": 4111, "bid": 4000, 
                    "ad_type": 4, "bid_type": 3, "ocpc_level": 2, "ocpc_bid": 100, "mt_id": 16518, 
                    "target_url":  "https://www.loving-1.com", "trans_type": 3, "open_flag":0,
                    "mt_json": "{'title':'zhenaihunajie','brand':'zhenai', "
                    "'duration':85, 'desc':'desc', 'reserved':{'naUrlGenerationType':1,'usePublic':1,'videoid':951788},'monitor_url':'',"
                    "'video_target_rcv_url':'','poster':'https://fc-video.cdn.bcebos.com/146354bfd2905521acd1874809418a0e.jpg','exposure_url':null,'url':'http://m.zhenai.com/from.do','user_portrait':'',"
                    "'video_url':'http://fcvbjbcebos.baidu.com/41b612dac6e71375e5c97e301dcca941.mp4','isSmartUrl':false,'videoid':951788,"
                    "'pictures':[{'image':'http://bj.bcebos.com/fc-feed/0/pic/27a675409859dfcb59f4e48959cbd6b7.jpg'}]}",
                    "comp_info": [{"comp_json_id": 12, "comp_mt_id": 16533}],
                    "pay_type": 1, 
                    "general_trans_info": {"product_ids": "11068624799,19595126,19595127", "eshop_type": "10"}},
                    {"idea_id": 22222, "unit_id": 123449, "plan_id": 449, "user_id": 41119, "bid": 4500, 
                    "ad_type": 4, "bid_type": 3, "ocpc_level": 2, "ocpc_bid": 200, "mt_id": 16518,
                    "target_url":  "https://www.loving-3.com?room_id=1001&456", "trans_type": 89,
                    "mt_json": "{'title':'zhenaihunajie','brand':'zhenai', "
                    "'duration':85, 'desc':'desc', 'reserved':{'naUrlGenerationType':1,'usePublic':1,'videoid':951788},'monitor_url':'',"
                    "'video_target_rcv_url':'','poster':'https://fc-video.cdn.bcebos.com/146354bfd2905521acd1874809418a0e.jpg','exposure_url':null,'url':'http://m.zhenai.com/from.do','user_portrait':'',"
                    "'video_url':'http://fcvbjbcebos.baidu.com/41b612dac6e71375e5c97e301dcca941.mp4','isSmartUrl':false,'videoid':951788,"
                    "'pictures':[{'image':'http://bj.bcebos.com/fc-feed/0/pic/27a675409859dfcb59f4e48959cbd6b7.jpg'}]}",
                    "pay_type": 1, "general_trans_info": {"product_ids": "2708566241", "eshop_type": "10"}},
                  {"idea_id": 33333, "unit_id": 123442, "plan_id": 442, "user_id": 41112, "bid": 4000, 
                    "ad_type": 4, "bid_type": 3, "ocpc_level": 2, "ocpc_bid": 100, "mt_id": 16515,
                    "target_url":  "https://www.loving-2.com?room_id=123&456", "trans_type": 4,
                    "pay_type": 2, "general_trans_info": {"product_ids": "19595126,19595127", "eshop_type": "10"}},
                  {"idea_id": 44444, "unit_id": 1234429, "plan_id": 4429, "user_id": 411129, "bid": 4000, 
                    "ad_type": 4, "bid_type": 3, "ocpc_level": 2, "ocpc_bid": 100, "mt_id": 16532,
                    "mt_json": "{'title':'zhenaihunajie','brand':'zhenai', "
                    "'duration':85, 'desc':'desc', 'reserved':{'naUrlGenerationType':1,'usePublic':1,'videoid':951788},'monitor_url':'',"
                    "'video_target_rcv_url':'','poster':'https://fc-video.cdn.bcebos.com/146354bfd2905521acd1874809418a0e.jpg','exposure_url':null,'url':'http://m.zhenai.com/from.do','user_portrait':'',"
                    "'video_url':'http://fcvbjbcebos.baidu.com/41b612dac6e71375e5c97e301dcca941.mp4','isSmartUrl':false,'videoid':951788,"
                    "'pictures':[{'image':'http://bj.bcebos.com/fc-feed/0/pic/27a675409859dfcb59f4e48959cbd6b7.jpg'}]}",
                    "target_url":  "https://www.loving-4.com?abc=456", "trans_type": 89,
                    "pay_type": 1, 
                    "general_trans_info": {"product_ids": "19595125,19595126,19595127", "eshop_type": "10"}}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        # set xbox_data
        xbox_info = []
        product_info1 = {}
        product_info1['field_metas'] = "{}"
        product_info1['image_metas'] = "{}"
        product_info1['flag'] = 1
        product_info1['huitu_videos'] = "{}"
        product_info1['key_name'] = copy.deepcopy(base_adrest_key_name())
        product_info1['value_index'] = copy.deepcopy(base_adrest_value_index())
        product_info1['values'] = copy.deepcopy(base_adrest_values())
        product_info1['values'][4] = '11111'
        xbox_info.append({"status":"0", "result_status": "0", "result": product_info1})

        product_info2 = copy.deepcopy(product_info1)
        product_info2['values'] = copy.deepcopy(base_adrest_values())
        product_info2['values'][4] = '22222'
        xbox_info.append({"status":"0", "result_status": "0", "result": product_info2})

        product_info3 = copy.deepcopy(product_info1)
        product_info3['values'] = copy.deepcopy(base_adrest_values())
        product_info3['values'][4] = '33333'
        xbox_info.append({"status":"0", "result_status": "0", "result": product_info3})

        product_info4 = copy.deepcopy(product_info1)
        product_info4['values'] = copy.deepcopy(base_adrest_values())
        product_info4['values'][4] = '44444'
        xbox_info.append({"status":"0", "result_status": "0", "result": product_info4})
        
        mapperdata = FeedAsXboxStubData()
        mapperdata.setShantouAdrestNew_MapperData(len(xbox_info), xbox_info)
        self.t.xboxstub.setMapper(mapperdata)        

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "res=(1,)"
        AssertTrue(self.t.checker.checkNoticeLogfromStr(exp_str))

        exp_str = "register_request dxd_order_opt_request new xbox:[shantou-paadrest-cdc-new]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str)) 

        exp_str = "DuxiaodianOrderOptimizeRequest info add key[19595125] success!"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "get idea[11111], dxd_floating_price[1.800000], dxd_floating_icon[www.image.com/1], "\
            "dxd_floating_origin_price[2.200000], dxd_floating_title[11111], "\
            "dxd_floating_button_url[http.vip.abc.com], dxd_floating_detail_url[http.vip.abc.com], "\
            "dxd_floating_subtitle[coupons], dxd_floating_taglist[tag1;tag2;tag3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "half_screen_url[http.vip.abc.com?fid=" 
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "&isFullScreen=false] is encode to [http.vip.abc.com%3Ffid%"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "json_dict na_url use half sku is [baiduboxapp://v7/vendor/ad/webPanel?params=%7B%22url%22%3A%22" \
                "http.vip.abc.com"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "%26isFullScreen%3Dfalse%22%2C%22height_ratio%22%3A0.900000%7D]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def testDuxiaodianSkuNaurlFull(self):
        """ testDuxiaodianSkunaurlFull """
        confdict = {
            "DYNC_enable_new_xbox_get_dxd_pay_type": "1",
            "DYNC_enable_dxd_pay_type_to_eshop_type": "1",
            "DYNC_bes_duxiaodian_dp_change":"1",
            "DYNC_add_bfid_and_bd_bxst_to_url":"1",
            "DYNC_enable_bd_vid_v2_update":"1",
            "DYNC_enable_bd_bxst_v2_update":"1",
            "DYNC_bes_duxiaodian_dp_change_sku":"1",
            "DYNC_bes_duxiaodian_dp_use_eshoptype":"1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("parse_gs_feed_idsg", "yes")
        self.t.feedas.ModifyConfByCfmod("global_params", "duxiaodian_order_optimize_xboxname_new", \
                "shantou-paadrest-cdc-new")
        self.t.feedas.ModifyConfByCfmod("feed_src_info",
            "feed_src_conf[src_id=1092].as_truncate_num", 4)
        self.t.feedas.ModifyConfByCfmod("show_control_exp",
                "show_src_exp_conf[src_id=1092].exper[exper_id=0].newstyle_show_mt_list",
                "16533,16524,16525,16526")

        self.t.feedas.ModifyConfByCfmod("style_plugin",
                "style_stage_desc[stage_name=adv_mt_json_process].style_strategy_desc[strategy_name=url_process]."\
                "style_plugin_desc[plugin_name=change_bes_duxiaodian_naurl].alive", 1)

        # set feed adrest stub
        fadata = FeedAsAdrestStubData()
        adrest_item = {"nst_items":[{"json": "{\"schema\":\"baiduboxapp://swan/"\
                "SuACI7MrscN6xGYk4OzWySRREIGTChNV_dev25799/wjz/abc\", ""\"from\":\"5101\", "\
                "\"ext\": {\"clickid\": \"xxx\"}, \"pagePath\":\"wjz/bdxd/product_detail?spuId=19595125\" }"
                , "json_id": 12, "mt_id": 16533}]}
        adrest_items = [adrest_item, adrest_item, adrest_item, adrest_item]
        fadata.setAdRest(len(adrest_items), adrest_items)
        self.t.adreststub.setFBData(fadata)

        # set adv data
        add_time = "2022-11-25 10:00:00"
        feedbsdata = FeedAsFeedProxyStubData() 
        update = [{"idea_id": 11111, "unit_id": 12344, "plan_id": 44, "user_id": 4111, "bid": 4000, 
                    "ad_type": 4, "bid_type": 3, "ocpc_level": 2, "ocpc_bid": 100, "mt_id": 16518, 
                    "target_url":  "https://www.loving-1.com", "trans_type": 3, "open_flag":0,
                    "mt_json": "{'title':'zhenaihunajie','brand':'zhenai', "
                    "'duration':85, 'desc':'desc', 'reserved':{'naUrlGenerationType':1,'usePublic':1,'videoid':951788},'monitor_url':'',"
                    "'video_target_rcv_url':'','poster':'https://fc-video.cdn.bcebos.com/146354bfd2905521acd1874809418a0e.jpg','exposure_url':null,'url':'http://m.zhenai.com/from.do','user_portrait':'',"
                    "'video_url':'http://fcvbjbcebos.baidu.com/41b612dac6e71375e5c97e301dcca941.mp4','isSmartUrl':false,'videoid':951788,"
                    "'pictures':[{'image':'http://bj.bcebos.com/fc-feed/0/pic/27a675409859dfcb59f4e48959cbd6b7.jpg'}]}",
                    "comp_info": [{"comp_json_id": 12, "comp_mt_id": 16533}],
                    "pay_type": 1, 
                    "general_trans_info": {"product_ids": "11068624799,19595126,19595127", "eshop_type": "10"}},
                    {"idea_id": 22222, "unit_id": 123449, "plan_id": 449, "user_id": 41119, "bid": 4500, 
                    "ad_type": 4, "bid_type": 3, "ocpc_level": 2, "ocpc_bid": 200, "mt_id": 16518,
                    "target_url":  "https://www.loving-3.com?room_id=1001&456", "trans_type": 89,
                    "mt_json": "{'title':'zhenaihunajie','brand':'zhenai', "
                    "'duration':85, 'desc':'desc', 'reserved':{'naUrlGenerationType':1,'usePublic':1,'videoid':951788},'monitor_url':'',"
                    "'video_target_rcv_url':'','poster':'https://fc-video.cdn.bcebos.com/146354bfd2905521acd1874809418a0e.jpg','exposure_url':null,'url':'http://m.zhenai.com/from.do','user_portrait':'',"
                    "'video_url':'http://fcvbjbcebos.baidu.com/41b612dac6e71375e5c97e301dcca941.mp4','isSmartUrl':false,'videoid':951788,"
                    "'pictures':[{'image':'http://bj.bcebos.com/fc-feed/0/pic/27a675409859dfcb59f4e48959cbd6b7.jpg'}]}",
                    "pay_type": 1, "general_trans_info": {"product_ids": "2708566241", "eshop_type": "10"}},
                  {"idea_id": 33333, "unit_id": 123442, "plan_id": 442, "user_id": 41112, "bid": 4000, 
                    "ad_type": 4, "bid_type": 3, "ocpc_level": 2, "ocpc_bid": 100, "mt_id": 16515,
                    "target_url":  "https://www.loving-2.com?room_id=123&456", "trans_type": 4,
                    "pay_type": 2, "general_trans_info": {"product_ids": "19595126,19595127", "eshop_type": "10"}},
                  {"idea_id": 44444, "unit_id": 1234429, "plan_id": 4429, "user_id": 411129, "bid": 4000, 
                    "ad_type": 4, "bid_type": 3, "ocpc_level": 2, "ocpc_bid": 100, "mt_id": 16532,
                    "mt_json": "{'title':'zhenaihunajie','brand':'zhenai', "
                    "'duration':85, 'desc':'desc', 'reserved':{'naUrlGenerationType':1,'usePublic':1,'videoid':951788},'monitor_url':'',"
                    "'video_target_rcv_url':'','poster':'https://fc-video.cdn.bcebos.com/146354bfd2905521acd1874809418a0e.jpg','exposure_url':null,'url':'http://m.zhenai.com/from.do','user_portrait':'',"
                    "'video_url':'http://fcvbjbcebos.baidu.com/41b612dac6e71375e5c97e301dcca941.mp4','isSmartUrl':false,'videoid':951788,"
                    "'pictures':[{'image':'http://bj.bcebos.com/fc-feed/0/pic/27a675409859dfcb59f4e48959cbd6b7.jpg'}]}",
                    "target_url":  "https://www.loving-4.com?abc=456", "trans_type": 89,
                    "pay_type": 1, 
                    "general_trans_info": {"product_ids": "19595125,19595126,19595127", "eshop_type": "10"}}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        # set xbox_data
        xbox_info = []
        product_info1 = {}
        product_info1['field_metas'] = "{}"
        product_info1['image_metas'] = "{}"
        product_info1['flag'] = 1
        product_info1['huitu_videos'] = "{}"
        product_info1['key_name'] = copy.deepcopy(base_adrest_key_name())
        product_info1['value_index'] = copy.deepcopy(base_adrest_value_index())
        product_info1['values'] = copy.deepcopy(base_adrest_values())
        product_info1['values'][4] = '11111'
        xbox_info.append({"status":"0", "result_status": "0", "result": product_info1})

        product_info2 = copy.deepcopy(product_info1)
        product_info2['values'] = copy.deepcopy(base_adrest_values())
        product_info2['values'][4] = '22222'
        xbox_info.append({"status":"0", "result_status": "0", "result": product_info2})

        product_info3 = copy.deepcopy(product_info1)
        product_info3['values'] = copy.deepcopy(base_adrest_values())
        product_info3['values'][4] = '33333'
        xbox_info.append({"status":"0", "result_status": "0", "result": product_info3})

        product_info4 = copy.deepcopy(product_info1)
        product_info4['values'] = copy.deepcopy(base_adrest_values())
        product_info4['values'][4] = '44444'
        xbox_info.append({"status":"0", "result_status": "0", "result": product_info4})
        
        mapperdata = FeedAsXboxStubData()
        mapperdata.setShantouAdrestNew_MapperData(len(xbox_info), xbox_info)
        self.t.xboxstub.setMapper(mapperdata)        

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "res=(1,)"
        AssertTrue(self.t.checker.checkNoticeLogfromStr(exp_str))

        exp_str = "duxiaodian get full_sku[http.vip.abc.com"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "is encode to [http.vip.abc.com%3Ffid%3D"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "json_dict na_url use full sku is [baiduboxapp://v1/easybrowse/open?newbrowser=0&url="\
                "http.vip.abc.com%3Ffid%3D"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "&showtitlebar=0&toolbaricons=%7B%22toolids%22%3A%20%5B%228%22%2C%2211%22"\
                "%2C%223%22%5D%7D&showtoolbar=1&lp_org_type=ad]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
