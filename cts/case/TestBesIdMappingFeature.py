#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: yanggang09
@copyright: Baidu Inc
@date: 2020.11.27
"""
from lib.feedasmodule.feedas_import import *
from lib.feedasmodule.reloadfile.bes_idmapping_feature import BesIdMappingFeature
from lib.feedasmodule.feedas_import import TransTypeTagDict


class TestBesIdMappingFeature(FeedAsCase):
    """
        TestBesIdMappingFeature function
    """
    OWNER = "yanggang09"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []
    def setUp(self):
        """公用配置等可在这里写"""
        confdict = {
            "src_num":1, 
            "src_id_0":1288,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"bes\",\"trans_info_list\":["
                "{\"key\":\"forum_id\",\"value\":\"3243258759843\"},"
                "{\"key\":\"forum_name\",\"value\":\"test1\"},"
                "{\"key\":\"forum_dir\",\"value\":\"test2\"},"
                "{\"key\":\"forum_second_dir\",\"value\":\"test21\"},"
                "{\"key\":\"page_name\", \"value\":\"FRS\"},"
                "{\"key\":\"thread_title\",\"value\":\"test4\"},"
                "{\"key\":\"forum_idfa\",\"value\":\"test5\"},"
                '{"key":"refresh_state","value":"3"},'
                '{"key":"refresh_count","value":"5"}'
            "]}",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;" + \
                    "wnettype:4;wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;" + \
                    "cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }    
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
            "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_status_new].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
            "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=" + \
            "set_status_before_predictor].alive", 1) 
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
            "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=send_predictor_async].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=smart_bid].plugin_desc[plugin_name=ocpc_bid].alive", 1)
        self.t.feedas.ModifyConfByCfmod("src_info",
                "src_infos[src_id=1288].product_type", "5")

        confdict = {"DYNC_add_convprofile": "1", 
                    "DYNC_enable_uas": "1",
                    "DYNC_parse_gs_feed_idsg": "1",
                    "DYNC_ums_srcids":"1",
                    # open parse ums data
                    "DYNC_attention_short_ums_keywords":"1",
                    "DYNC_attention_video_ums_keywords":"1",
                    "DYNC_seperate_roiq_model": "1",
                    "DYNC_use_predictor_buffer": "1"
                    }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("parse_gs_feed_idsg", "yes")
        self.t.feedas.restart()
     
    def test_bes_idmapping_feature(self):
        """ 
        test_bes_idmapping_feature
        """
        results = [{"instance_error_no": 0, "instance_results": [{"q_error_no": 0, "q_name": "feedbesroihq", 
                                                            "q": 0.044, "pv": 1, "is_pv_conf": False}]},
                    {"instance_error_no": 0, "instance_results": [{"q_error_no": 0, "q_name": "feedbesroihq", 
                                                            "q": 0.024, "pv": 1, "is_pv_conf": False}]},
                    {"instance_error_no": 0, "instance_results": [{"q_error_no": 0, "q_name": "feedbesroihq", 
                                                            "q": 0.014, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setFeedBesRoiHqData(results)

        add_time = "2020-05-21 00:00:00"

        bes_idmapping_feature = BesIdMappingFeature()
        bes_idmapping_feature.append(**{"id_type": 2, "id": 456789, "bes_mp_userid": 123456789, 
            "bes_mp_planid": 555666, "bes_mp_unitid": 777888, "bes_mp_ideaid": 111222, 
            "bes_mp_transid": 333444, "bes_mp_mtid": 666777, "bes_mp_brand": "bes_brand2", 
            "bes_mp_title":"bes_title2", "bes_mp_transtype":"1"}) 
        bes_idmapping_feature.append(**{"id_type": 4, "id": 987654, "bes_mp_userid": 987654321, 
            "bes_mp_planid": 666555, "bes_mp_unitid": 888777, "bes_mp_ideaid": 222111, 
            "bes_mp_transid": 0, "bes_mp_mtid": 0, "bes_mp_brand": "bes_brand4", 
            "bes_mp_title":"bes_title4", "bes_mp_transtype":"1"}) 
        self.t.feedas.setReloadFile(BesIdMappingFeature, bes_idmapping_feature)

        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"idea_id":666666, "unit_id":777777, "plan_id":888888, "user_id":999999, "bid":4000, 
                    "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, "trans_type":4, "mt_id":23, 
                    "brand": "brand111", "title": "title1", "general_trans_info":{"add_time":add_time}},
                  {"idea_id":111111, "unit_id":987654, "plan_id":333333, "user_id":222222, "bid":4000, 
                    "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, "trans_type":4, "mt_id":21, 
                    "brand": "brand222", "title": "title2", "general_trans_info":{"add_time":add_time}},
                  {"idea_id":222222, "unit_id":123456, "plan_id":56789, "user_id":456789, "bid":4000, 
                    "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, "trans_type":4, "mt_id":22, 
                    "brand": "brand333", "title": "title3", "general_trans_info":{"add_time":add_time}}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        
        # set trans_id
        ocpc_transid_dict = OcpcTransidDict()
        ocpc_transid_dict.append(**{"unit_id": 777777, "trans_id": 777000})
        ocpc_transid_dict.append(**{"unit_id": 987654, "trans_id": 987000})
        ocpc_transid_dict.append(**{"unit_id": 123456, "trans_id": 123000})
        self.t.feedas.setReloadFile(OcpcTransidDict, ocpc_transid_dict) 
        
        confdict = {"DYNC_gst_predictor": "1", 
                    "DYNC_move_all_strategy_q": "1",
                    "DYNC_enable_gst_predictor_yacl": "1",
                    "DYNC_enable_model_monitor":"1",
                    "DYNC_feedproxy_switch":"1",
                    "DYNC_move_roiq_to_gst_predictor":"1",
                    "DYNC_fix_predictor_wait_time":"1",
                    "DYNC_enable_bes_idmapping":"1",
                    }
        self.t.feedas.setConfsValue("switches", **confdict) 
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
            "new_predict_phases[phase_name=unified_predict_phase].models[model_name=feedbesroihq].enabled", 1)

        #打开异步接口
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[" + \
            "plugin_name=interact_with_predictor].alive", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=send_predictor_async].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=recv_predictor_async_new].alive", 1)

        self.t.feedas.restart()
        self.t.tester.sendReq()
        
        exp_str = "bes idmapping success: userid[999999] planid[888888] unitid[777777] ideaid[666666] " + \
                "transid[777000] mtid[23] brand[brand111] title[title1]: mp_userid[0] mp_planid[0] mp_unitid[0] " + \
                "mp_ideaid[0] mp_transid[0] mp_mtid[0] mp_brand[-] mp_title[-]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "bes idmapping success: userid[222222] planid[333333] unitid[987654] ideaid[111111] " + \
                "transid[987000] mtid[21] brand[brand222] title[title2]: mp_userid[987654321] mp_planid[666555] " + \
                "mp_unitid[888777] mp_ideaid[222111] mp_transid[0] mp_mtid[0] " + \
                "mp_brand[bes_brand4] mp_title[bes_title4]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "bes idmapping success: userid[456789] planid[56789] unitid[123456] ideaid[222222] " + \
                "transid[123000] mtid[22] brand[brand333] title[title3]: " + \
                "mp_userid[123456789] mp_planid[555666] mp_unitid[777888] mp_ideaid[111222] " + \
                "mp_transid[333444] mp_mtid[666777] mp_brand[bes_brand2] mp_title[bes_title2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
    
    def test_bes_mp_transtype_tag(self):
        """ 
        test_bes_idmapping_feature_add_transtype
        """
        results = [{"instance_error_no": 0, "instance_results": [{"q_error_no": 0, "q_name": "feedbesroihq", 
                                                            "q": 0.044, "pv": 1, "is_pv_conf": False}]},
                    {"instance_error_no": 0, "instance_results": [{"q_error_no": 0, "q_name": "feedbesroihq", 
                                                            "q": 0.024, "pv": 1, "is_pv_conf": False}]},
                    {"instance_error_no": 0, "instance_results": [{"q_error_no": 0, "q_name": "feedbesroihq", 
                                                            "q": 0.014, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setFeedBesRoiHqData(results)

        add_time = "2020-05-21 00:00:00"

        bes_idmapping_feature = BesIdMappingFeature()
        bes_idmapping_feature.append(**{"id_type": 2, "id": 999999, "bes_mp_userid": 123456789, 
            "bes_mp_planid": 555666, "bes_mp_unitid": 777888, "bes_mp_ideaid": 111222, 
            "bes_mp_transid": 333444, "bes_mp_mtid": 666777, "bes_mp_brand": "bes_brand2", 
            "bes_mp_title":"bes_title2", "bes_mp_transtype":"222"}) 
        bes_idmapping_feature.append(**{"id_type": 2, "id": 222222, "bes_mp_userid": 987654321, 
            "bes_mp_planid": 666555, "bes_mp_unitid": 888777, "bes_mp_ideaid": 222111, 
            "bes_mp_transid": 0, "bes_mp_mtid": 0, "bes_mp_brand": "bes_brand4", 
            "bes_mp_title":"bes_title4", "bes_mp_transtype":"3"}) 
        bes_idmapping_feature.append(**{"id_type": 2, "id": 456789, "bes_mp_userid": 987654321, 
            "bes_mp_planid": 666555, "bes_mp_unitid": 888777, "bes_mp_ideaid": 222111, 
            "bes_mp_transid": 0, "bes_mp_mtid": 0, "bes_mp_brand": "bes_brand4", 
            "bes_mp_title":"bes_title4", "bes_mp_transtype":"1234"}) 
        self.t.feedas.setReloadFile(BesIdMappingFeature, bes_idmapping_feature)

        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"idea_id":111111, "unit_id":777777, "plan_id":888888, "user_id":999999, "bid":4000, 
                    "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, "trans_type":10, "mt_id":23, 
                    "brand": "brand111", "title": "title1", "general_trans_info":{"add_time":add_time}},
                  {"idea_id":222222, "unit_id":987654, "plan_id":333333, "user_id":222222, "bid":4000, 
                    "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, "trans_type":10, "mt_id":21, 
                    "brand": "brand222", "title": "title2", "general_trans_info":{"add_time":add_time}},
                  {"idea_id":333333, "unit_id":123456, "plan_id":56789, "user_id":456789, "bid":4000, 
                    "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, "trans_type":10, "mt_id":22, 
                    "brand": "brand333", "title": "title3", "general_trans_info":{"add_time":add_time}}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        

        transtype_dict = TransTypeTagDict()
        transtype_dict.append(**{'trans_type': "3", 'tag': "1"})
        transtype_dict.append(**{'trans_type': "4", 'tag': "2"})
        transtype_dict.append(**{'trans_type': "20", 'tag': "3"})
        transtype_dict.append(**{'trans_type': "222", 'tag': "4"})
        transtype_dict.append(**{'trans_type': "10", 'tag': "5"})
        # level_transtype_dict.append(**{"level": '444', "level_tag": "1", 'trans_type': "20", 'tag': "3"})
        self.t.feedas.setReloadFile(TransTypeTagDict, transtype_dict)

        # set trans_id
        ocpc_transid_dict = OcpcTransidDict()
        ocpc_transid_dict.append(**{"unit_id": 777777, "trans_id": 777000})
        ocpc_transid_dict.append(**{"unit_id": 987654, "trans_id": 987000})
        ocpc_transid_dict.append(**{"unit_id": 123456, "trans_id": 123000})
        self.t.feedas.setReloadFile(OcpcTransidDict, ocpc_transid_dict) 
        
        confdict = {"DYNC_gst_predictor": "1", 
                    "DYNC_move_all_strategy_q": "1",
                    "DYNC_enable_gst_predictor_yacl": "1",
                    "DYNC_enable_model_monitor":"1",
                    "DYNC_feedproxy_switch":"1",
                    "DYNC_move_roiq_to_gst_predictor":"1",
                    "DYNC_fix_predictor_wait_time":"1",
                    "DYNC_enable_bes_idmapping":"1",
                    "DYNC_enable_bes_id_mapping_transtype":"1",
                    "DYNC_enable_mp_transtype_tag":"1",
                    "DYNC_bes_media_info":"1",
                    "DYNC_add_bes_field":"1",
                    "DYNC_monitor_url_add_media_id": "1",
                    "DYNC_notice_add_tu_appsid_fix": "1",
                    "DYNC_enable_repair_video_tag": "1",
                    "DYNC_enable_feedbesroihq": "1",
                    "DYNC_enable_fix_forum_feas": "1",
                    "DYNC_bes_smart_bid_fix": "1",
                    "DYNC_bes_media_info": "1",
                    "DYNC_enable_user_flowid": "1",
                    "DYNC_ocpc_first_level_request_feedroiq": "1",
                    "DYNC_add_bes_related_field":"1",
                    "DYNC_enable_feedbesroihq_level_transtype_tag":"1",
                    }
        self.t.feedas.setConfsValue("switches", **confdict) 
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
            "new_predict_phases[phase_name=unified_predict_phase].models[model_name=feedbesroihq].enabled", 1)

        #打开异步接口
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[" + \
            "plugin_name=interact_with_predictor].alive", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=send_predictor_async].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=recv_predictor_async_new].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare]."\
                        "plugin_desc[plugin_name=set_status_before_predictor].alive", 1)
 
        self.t.feedas.restart()
        self.t.tester.sendReq()
        
        exp_str = "[get_transtype_tag] adv ideaid[111111] mp_transtype_tag=[4]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[get_transtype_tag] adv ideaid[111111] tag=[4]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[get_transtype_tag] adv ideaid[222222] mp_transtype_tag=[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[get_transtype_tag] adv ideaid[222222] tag=[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[get_transtype_tag] adv ideaid[333333] tag=[5]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))



    def test_new_bes_mp_transtype_tag(self):
        """ 
        test_bes_idmapping_feature_add_transtype
        """
        results = [{"instance_error_no": 0, "instance_results": [{"q_error_no": 0, "q_name": "feedbesroihq", 
                                                            "q": 0.044, "pv": 1, "is_pv_conf": False}]},
                    {"instance_error_no": 0, "instance_results": [{"q_error_no": 0, "q_name": "feedbesroihq", 
                                                            "q": 0.024, "pv": 1, "is_pv_conf": False}]},
                    {"instance_error_no": 0, "instance_results": [{"q_error_no": 0, "q_name": "feedbesroihq", 
                                                            "q": 0.014, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setFeedBesRoiHqData(results)

        add_time = "2020-05-21 00:00:00"

        bes_idmapping_feature = BesIdMappingFeature()
        bes_idmapping_feature.append(**{"id_type": 2, "id": 999999, "bes_mp_userid": 123456789, 
            "bes_mp_planid": 555666, "bes_mp_unitid": 777888, "bes_mp_ideaid": 111222, 
            "bes_mp_transid": 333444, "bes_mp_mtid": 666777, "bes_mp_brand": "bes_brand2", 
            "bes_mp_title":"bes_title2", "bes_mp_transtype":"222"}) 
        bes_idmapping_feature.append(**{"id_type": 2, "id": 222222, "bes_mp_userid": 987654321, 
            "bes_mp_planid": 666555, "bes_mp_unitid": 888777, "bes_mp_ideaid": 222111, 
            "bes_mp_transid": 0, "bes_mp_mtid": 0, "bes_mp_brand": "bes_brand4", 
            "bes_mp_title":"bes_title4", "bes_mp_transtype":"3"}) 
        bes_idmapping_feature.append(**{"id_type": 2, "id": 52315534, "bes_mp_userid": 52315534, 
            "bes_mp_planid": 666555, "bes_mp_unitid": 888777, "bes_mp_ideaid": 222111, 
            "bes_mp_transid": 0, "bes_mp_mtid": 0, "bes_mp_brand": "bes_brand4", 
            "bes_mp_title":"bes_title4", "bes_mp_transtype":"1234"}) 
        self.t.feedas.setReloadFile(BesIdMappingFeature, bes_idmapping_feature)

        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"idea_id":111111, "unit_id":777777, "plan_id":888888, "user_id":999999, "bid":4000, 
                    "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, "trans_type":71, "mt_id":23, 
                    "brand": "brand111", "title": "title1", "general_trans_info":{"add_time":add_time}},
                  {"idea_id":222222, "unit_id":987654, "plan_id":333333, "user_id":222222, "bid":4000, 
                    "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, "trans_type":10, "mt_id":21, 
                    "brand": "brand222", "title": "title2", "general_trans_info":{"add_time":add_time}},
                  {"idea_id":555555, "unit_id":123456, "plan_id":56789, "user_id":52390179, "bid":4000, 
                    "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, "trans_type":10, "mt_id":22, 
                    "brand": "brand333", "title": "title3", "general_trans_info":{"add_time":add_time}},
                  {"idea_id":333333, "unit_id":123456, "plan_id":56789, "user_id":52315534, "bid":4000, 
                    "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, "trans_type":10, "mt_id":22, 
                    "brand": "brand333", "title": "title3", "general_trans_info":{"add_time":add_time}}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        

        # transtype_dict = TransTypeTagDict()
        # transtype_dict.append(**{'trans_type': "3", 'tag': "1"})
        # transtype_dict.append(**{'trans_type': "4", 'tag': "2"})
        # transtype_dict.append(**{'trans_type': "20", 'tag': "3"})
        # transtype_dict.append(**{'trans_type': "222", 'tag': "4"})
        # transtype_dict.append(**{'trans_type': "10", 'tag': "5"})
        # # level_transtype_dict.append(**{"level": '444', "level_tag": "1", 'trans_type': "20", 'tag': "3"})
        # self.t.feedas.setReloadFile(TransTypeTagDict, transtype_dict)

        # set trans_id
        ocpc_transid_dict = OcpcTransidDict()
        ocpc_transid_dict.append(**{"unit_id": 777777, "trans_id": 777000})
        ocpc_transid_dict.append(**{"unit_id": 987654, "trans_id": 987000})
        ocpc_transid_dict.append(**{"unit_id": 123456, "trans_id": 123000})
        self.t.feedas.setReloadFile(OcpcTransidDict, ocpc_transid_dict) 
        
        confdict = {"DYNC_gst_predictor": "1", 
                    "DYNC_move_all_strategy_q": "1",
                    "DYNC_enable_gst_predictor_yacl": "1",
                    "DYNC_enable_model_monitor":"1",
                    "DYNC_feedproxy_switch":"1",
                    "DYNC_move_roiq_to_gst_predictor":"1",
                    "DYNC_fix_predictor_wait_time":"1",
                    "DYNC_enable_bes_idmapping":"1",
                    "DYNC_enable_bes_id_mapping_transtype":"1",
                    "DYNC_enable_mp_transtype_tag":"1",
                    "DYNC_bes_media_info":"1",
                    "DYNC_add_bes_field":"1",
                    "DYNC_monitor_url_add_media_id": "1",
                    "DYNC_notice_add_tu_appsid_fix": "1",
                    "DYNC_enable_repair_video_tag": "1",
                    "DYNC_enable_feedbesroihq": "1",
                    "DYNC_enable_fix_forum_feas": "1",
                    "DYNC_bes_smart_bid_fix": "1",
                    "DYNC_bes_media_info": "1",
                    "DYNC_enable_user_flowid": "1",
                    "DYNC_ocpc_first_level_request_feedroiq": "1",
                    "DYNC_add_bes_related_field":"1",
                    "DYNC_enable_bes_new_transtype_tag":"1",
                    "DYNC_enable_feedbesroihq_level_transtype_tag":"1",
                    }
        self.t.feedas.setConfsValue("switches", **confdict) 
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
            "new_predict_phases[phase_name=unified_predict_phase].models[model_name=feedbesroihq].enabled", 1)

        #打开异步接口
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[" + \
            "plugin_name=interact_with_predictor].alive", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=send_predictor_async].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=recv_predictor_async_new].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare]."\
                        "plugin_desc[plugin_name=set_status_before_predictor].alive", 1)
 
        self.t.feedas.restart()
        self.t.tester.sendReq()
        
        exp_str = "adv ideaid[111111] new_transtype_tag=[4]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv ideaid[111111] new_transtype_tag=[4]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "adv ideaid[222222] new_mp_transtype_tag=[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv ideaid[222222] new_transtype_tag=[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "adv ideaid[333333] new_userid_transtype_tag=[8]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv ideaid[333333] new_transtype_tag=[8]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "adv ideaid[555555] new_userid_transtype_tag=[8]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv ideaid[555555] new_transtype_tag=[8]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_remainq_new_transtype_tag(self):
        """ 
        test_bes_idmapping_feature_add_transtype
        """
        results = [{"instance_error_no": 0, "instance_results": [{"q_error_no": 0, "q_name": "feedbesroihq", 
                                                            "q": 0.044, "pv": 1, "is_pv_conf": False}]},
                    {"instance_error_no": 0, "instance_results": [{"q_error_no": 0, "q_name": "feedbesroihq", 
                                                            "q": 0.024, "pv": 1, "is_pv_conf": False}]},
                    {"instance_error_no": 0, "instance_results": [{"q_error_no": 0, "q_name": "feedbesroihq", 
                                                            "q": 0.014, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setFeedBesRoiHqData(results)

        add_time = "2020-05-21 00:00:00"

        bes_idmapping_feature = BesIdMappingFeature()
        bes_idmapping_feature.append(**{"id_type": 2, "id": 999999, "bes_mp_userid": 123456789, 
            "bes_mp_planid": 555666, "bes_mp_unitid": 777888, "bes_mp_ideaid": 111222, 
            "bes_mp_transid": 333444, "bes_mp_mtid": 666777, "bes_mp_brand": "bes_brand2", 
            "bes_mp_title":"bes_title2", "bes_mp_transtype":"222"}) 
        bes_idmapping_feature.append(**{"id_type": 2, "id": 222222, "bes_mp_userid": 987654321, 
            "bes_mp_planid": 666555, "bes_mp_unitid": 888777, "bes_mp_ideaid": 222111, 
            "bes_mp_transid": 0, "bes_mp_mtid": 0, "bes_mp_brand": "bes_brand4", 
            "bes_mp_title":"bes_title4", "bes_mp_transtype":"3"}) 
        bes_idmapping_feature.append(**{"id_type": 2, "id": 52315534, "bes_mp_userid": 52315534, 
            "bes_mp_planid": 666555, "bes_mp_unitid": 888777, "bes_mp_ideaid": 222111, 
            "bes_mp_transid": 0, "bes_mp_mtid": 0, "bes_mp_brand": "bes_brand4", 
            "bes_mp_title":"bes_title4", "bes_mp_transtype":"1234"}) 
        self.t.feedas.setReloadFile(BesIdMappingFeature, bes_idmapping_feature)

        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"idea_id":111111, "unit_id":777777, "plan_id":888888, "user_id":999999, "bid":4000, 
                    "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, "trans_type":71, "mt_id":23, 
                    "brand": "brand111", "title": "title1", "general_trans_info":{"add_time":add_time}},
                  {"idea_id":222222, "unit_id":987654, "plan_id":333333, "user_id":222222, "bid":4000, 
                    "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, "trans_type":10, "mt_id":21, 
                    "brand": "brand222", "title": "title2", "general_trans_info":{"add_time":add_time}},
                  {"idea_id":555555, "unit_id":123456, "plan_id":56789, "user_id":52390179, "bid":4000, 
                    "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, "trans_type":10, "mt_id":22, 
                    "brand": "brand333", "title": "title3", "general_trans_info":{"add_time":add_time}},
                  {"idea_id":333333, "unit_id":123456, "plan_id":56789, "user_id":52315534, "bid":4000, 
                    "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, "trans_type":10, "mt_id":22, 
                    "brand": "brand333", "title": "title3", "general_trans_info":{"add_time":add_time}}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
       
        bes_remaindeeproiq_userid_dict = FeedbesremaindeeproiqUseridDict()
        bes_remaindeeproiq_userid_dict.append(**{"userid": '999999', "deep_trans_type": "0",
                                                 "remain_deep_trans_type": "12345"})
        self.t.feedas.setReloadFile(
            FeedbesremaindeeproiqUseridDict, bes_remaindeeproiq_userid_dict) 

        # transtype_dict = TransTypeTagDict()
        # transtype_dict.append(**{'trans_type': "3", 'tag': "1"})
        # transtype_dict.append(**{'trans_type': "4", 'tag': "2"})
        # transtype_dict.append(**{'trans_type': "20", 'tag': "3"})
        # transtype_dict.append(**{'trans_type': "222", 'tag': "4"})
        # transtype_dict.append(**{'trans_type': "10", 'tag': "5"})
        # # level_transtype_dict.append(**{"level": '444', "level_tag": "1", 'trans_type': "20", 'tag': "3"})
        # self.t.feedas.setReloadFile(TransTypeTagDict, transtype_dict)

        # set trans_id
        ocpc_transid_dict = OcpcTransidDict()
        ocpc_transid_dict.append(**{"unit_id": 777777, "trans_id": 777000})
        ocpc_transid_dict.append(**{"unit_id": 987654, "trans_id": 987000})
        ocpc_transid_dict.append(**{"unit_id": 123456, "trans_id": 123000})
        self.t.feedas.setReloadFile(OcpcTransidDict, ocpc_transid_dict) 
        
        confdict = {"DYNC_gst_predictor": "1", 
                    "DYNC_move_all_strategy_q": "1",
                    "DYNC_enable_gst_predictor_yacl": "1",
                    "DYNC_enable_model_monitor":"1",
                    "DYNC_feedproxy_switch":"1",
                    "DYNC_move_roiq_to_gst_predictor":"1",
                    "DYNC_fix_predictor_wait_time":"1",
                    "DYNC_enable_bes_idmapping":"1",
                    "DYNC_enable_bes_id_mapping_transtype":"1",
                    "DYNC_enable_mp_transtype_tag":"1",
                    "DYNC_bes_media_info":"1",
                    "DYNC_add_bes_field":"1",
                    "DYNC_monitor_url_add_media_id": "1",
                    "DYNC_notice_add_tu_appsid_fix": "1",
                    "DYNC_enable_repair_video_tag": "1",
                    "DYNC_enable_feedbesroihq": "1",
                    "DYNC_enable_fix_forum_feas": "1",
                    "DYNC_bes_smart_bid_fix": "1",
                    "DYNC_bes_media_info": "1",
                    "DYNC_enable_user_flowid": "1",
                    "DYNC_ocpc_first_level_request_feedroiq": "1",
                    "DYNC_add_bes_related_field":"1",
                    "DYNC_enable_remainq_transtype_tag":"1",
                    "DYNC_enable_feedbesroihq_level_transtype_tag":"1",
                    "DYNC_enable_bes_remaindeeproiq_framework": "1"
                    }

        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setConfsValue("switches", **confdict) 
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
            "new_predict_phases[phase_name=unified_predict_phase].models[model_name=feedbesroihq].enabled", 1)

        #打开异步接口
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[" + \
            "plugin_name=interact_with_predictor].alive", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=send_predictor_async].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=recv_predictor_async_new].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare]."\
                        "plugin_desc[plugin_name=set_status_before_predictor].alive", 1)
 
        self.t.feedas.restart()
        self.t.tester.sendReq()
        
        exp_str = "adv ideaid[111111] new_transtype_tag=[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        

    def test(self):
        """ 
        test_bes_idmapping_feature_add_deeptranstype
        """
        results = [{"instance_error_no": 0, "instance_results": [{"q_error_no": 0, "q_name": "feedbesroihq", 
                                                            "q": 0.044, "pv": 1, "is_pv_conf": False}]},
                    {"instance_error_no": 0, "instance_results": [{"q_error_no": 0, "q_name": "feedbesroihq", 
                                                            "q": 0.024, "pv": 1, "is_pv_conf": False}]},
                    {"instance_error_no": 0, "instance_results": [{"q_error_no": 0, "q_name": "feedbesroihq", 
                                                            "q": 0.014, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setFeedBesRoiHqData(results)

        add_time = "2020-05-21 00:00:00"

        bes_idmapping_feature = BesIdMappingFeature()
        bes_idmapping_feature.append(**{"id_type": 2, "id": 456789, "bes_mp_userid": 123456789, 
            "bes_mp_planid": 555666, "bes_mp_unitid": 777888, "bes_mp_ideaid": 111222, 
            "bes_mp_transid": 333444, "bes_mp_mtid": 666777, "bes_mp_brand": "bes_brand2", 
            "bes_mp_title":"bes_title2", "bes_mp_transtype":"1", "bes_mp_deeptranstype":"28"}) 
        bes_idmapping_feature.append(**{"id_type": 4, "id": 987654, "bes_mp_userid": 987654321, 
            "bes_mp_planid": 666555, "bes_mp_unitid": 888777, "bes_mp_ideaid": 222111, 
            "bes_mp_transid": 0, "bes_mp_mtid": 0, "bes_mp_brand": "bes_brand4", 
            "bes_mp_title":"bes_title4", "bes_mp_transtype":"1", "bes_mp_deeptranstype":"28"}) 
        self.t.feedas.setReloadFile(BesIdMappingFeature, bes_idmapping_feature)

        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"idea_id":666666, "unit_id":777777, "plan_id":888888, "user_id":999999, "bid":4000, 
                    "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, "trans_type":4, "mt_id":23, 
                    "brand": "brand111", "title": "title1", "general_trans_info":{"add_time":add_time}},
                  {"idea_id":111111, "unit_id":987654, "plan_id":333333, "user_id":222222, "bid":4000, 
                    "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, "trans_type":4, "mt_id":21, 
                    "brand": "brand222", "title": "title2", "general_trans_info":{"add_time":add_time}},
                  {"idea_id":222222, "unit_id":123456, "plan_id":56789, "user_id":456789, "bid":4000, 
                    "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, "trans_type":4, "mt_id":22, 
                    "brand": "brand333", "title": "title3", "general_trans_info":{"add_time":add_time}}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        
        # set trans_id
        ocpc_transid_dict = OcpcTransidDict()
        ocpc_transid_dict.append(**{"unit_id": 777777, "trans_id": 777000})
        ocpc_transid_dict.append(**{"unit_id": 987654, "trans_id": 987000})
        ocpc_transid_dict.append(**{"unit_id": 123456, "trans_id": 123000})
        self.t.feedas.setReloadFile(OcpcTransidDict, ocpc_transid_dict) 
        
        confdict = {"DYNC_gst_predictor": "1", 
                    "DYNC_move_all_strategy_q": "1",
                    "DYNC_enable_gst_predictor_yacl": "1",
                    "DYNC_enable_model_monitor":"1",
                    "DYNC_feedproxy_switch":"1",
                    "DYNC_move_roiq_to_gst_predictor":"1",
                    "DYNC_fix_predictor_wait_time":"1",
                    "DYNC_enable_bes_idmapping":"1",
                    "DYNC_enable_bes_id_mapping_transtype":"1",
                    "DYNC_enable_bes_id_mapping_deeptranstype":"1"
                    }
        self.t.feedas.setConfsValue("switches", **confdict) 
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
            "new_predict_phases[phase_name=unified_predict_phase].models[model_name=feedbesroihq].enabled", 1)

        #打开异步接口
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[" + \
            "plugin_name=interact_with_predictor].alive", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=send_predictor_async].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=recv_predictor_async_new].alive", 1)

        self.t.feedas.restart()
        self.t.tester.sendReq()
        
        exp_str = "bes idmapping success: userid[999999] planid[888888] unitid[777777] ideaid[666666] " + \
                "transid[777000] mtid[23] brand[brand111] title[title1]: mp_userid[0] mp_planid[0] mp_unitid[0] " + \
                "mp_ideaid[0] mp_transid[0] mp_mtid[0] mp_brand[-] mp_title[-]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "bes idmapping success: userid[222222] planid[333333] unitid[987654] ideaid[111111] " + \
                "transid[987000] mtid[21] brand[brand222] title[title2]: mp_userid[987654321] mp_planid[666555] " + \
                "mp_unitid[888777] mp_ideaid[222111] mp_transid[0] mp_mtid[0] " + \
                "mp_brand[bes_brand4] mp_title[bes_title4] mp_transtype[1] mp_deeptranstype[28]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "bes idmapping success: userid[456789] planid[56789] unitid[123456] ideaid[222222] " + \
                "transid[123000] mtid[22] brand[brand333] title[title3]: " + \
                "mp_userid[123456789] mp_planid[555666] mp_unitid[777888] mp_ideaid[111222] " + \
                "mp_transid[333444] mp_mtid[666777] mp_brand[bes_brand2] mp_title[bes_title2] mp_transtype[1] mp_deeptranstype[28]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        

