#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: zhaorutao
@copyright: Baidu Inc
@date: 2020.06.19
"""
from lib.feedasmodule.feedas_import import *
import time

class TestBesAttetion(FeedAsCase):
    """
    TestBesAttetion
    """
    OWNER = "zhaorutao"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """公用配置等可在这里写"""

        confdict = {
            "src_num":1,
            "src_id_0":1251,
            "req_num_0":3,
            "passport":32432432,
            "baidu_id":"baiduid123",
            "req_print":"wadptid:1;wuid:wiaui_1309841333_7833;wosid:1;\
            wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;cuid:cuid123"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)


    def testBesAttetionFea(self):
        """
        test bes attention fea
        """

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_set_no_upin_srcids", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_add_user_xbox_center", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_attention_xbox", "1")
        self.t.feedas.ModifyConfByCfmod("global_params", "novel_scene_srcids", "1251")
        self.t.feedas.ModifyConfByCfmod("global_params", "feednnnsq_srcids", "1251")
        
        mapperdata = FeedAsXboxStubData()
        xboxData = {
                "status":"0",
                "result_status":"0",
                "result":{
                    "bes_refresh_state": "1", "bes_refresh_count": "10", \
                    "bes_category_profile": "10%023%022%0210", "bes_site_profile": "百度视频%0225%026", \
                    "bes_feed_attention_video": "喜剧片%02战争片", "bes_feed_attention_short_attentions": "男频_同人_玄幻", \
                    "bes_realtime_total_status": "123-2", \
                    "bes_realtime_ideaid_status": "72480628588:1-0%0270611234838:1-0", \
                    "bes_realtime_mtid_status": "3176:53-2%0216515:62-0"
                }
        }
        xboxInfo = [xboxData]
        mapperdata.setBesAttention_MapperData(len(xboxInfo), xboxInfo)
        self.t.xboxstub.setMapper(mapperdata)
        
        self.t.feedas.setGflag("enable_feednnnsq")
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                                        "new_predict_phases[phase_name=unified_predict_phase].models[model_name=feednnnsq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
                "gid_conf[1].stra_desc[name=data_prepare].plugin_desc[plugin_name=send_predictor_async].alive", "1")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
                "gid_conf[1].stra_desc[name=data_prepare].plugin_desc[plugin_name=recv_predictor_async_new].alive", "1")
        confdict = {"DYNC_enable_feednnnsq": "1",
                    "DYNC_feedproxy_switch": "1"}
        self.t.feedas.setConfsValue("switches", **confdict)

        feedproxydata = FeedAsFeedProxyStubData()
        update = [{"idea_id": 111, "bid": 100, "ad_type": 4, "q_value": 20000},
                  {"idea_id": 222, "bid": 100, "ad_type": 4, "q_value": 20000},
                  {"idea_id": 333, "bid": 100, "ad_type": 4, "q_value": 20000}]
        feedproxydata.setAd(len(update), update)

        self.t.feedproxystub.setFPData(feedproxydata)
        results = [{"instance_error_no": 0, "instance_results": [
                       {"q_error_no": 0, "q_name": "feednnnsq", "q": 0.222, "pv": 1, "is_pv_conf": False}]},
                   {"instance_error_no": 0, "instance_results": [
                       {"q_error_no": 0, "q_name": "feednnnsq", "q": 0.233, "pv": 1, "is_pv_conf": False}]},
                   {"instance_error_no": 0, "instance_results": [
                       {"q_error_no": 0, "q_name": "feednnnsq", "q": 0.244, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setFeednnnsqData(results)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "bes_refresh_state:[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "bes_refresh_count:[10]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "bes_category_profile:[10%023%022%0210]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "bes_site_profile:[百度视频%0225%026]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "bes_feed_attention_video:[喜剧片%02战争片]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "bes_feed_attention_short_attentions:[男频_同人_玄幻]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "bes_realtime_total_status:[123-2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "bes_realtime_ideaid_status:[72480628588:1-0%0270611234838:1-0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "bes_realtime_mtid_status:[3176:53-2%0216515:62-0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testBesAttetionShitu(self):
        """
        test bes attention shitu
        """

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_set_no_upin_srcids", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_add_user_xbox_center", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_attention_xbox", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_attention_shitu", "1")
        self.t.feedas.ModifyConfByCfmod("global_params", "novel_scene_srcids", "1251")
        self.t.feedas.ModifyConfByCfmod("global_params", "feednnnsq_srcids", "1251")
        
        mapperdata = FeedAsXboxStubData()
        xboxData = {
                "status":"0",
                "result_status":"0",
                "result":{
                    "bes_refresh_state": "1", "bes_refresh_count": "10", \
                    "bes_category_profile": "10%023%022%0210", "bes_site_profile": "百度视频%0225%026", \
                    "bes_feed_attention_video": "喜剧片%02战争片", "bes_feed_attention_short_attentions": "男频_同人_玄幻", \
                    "bes_realtime_total_status": "123-2", \
                    "bes_realtime_ideaid_status": "72480628588:1-0%0270611234838:1-0", \
                    "bes_realtime_mtid_status": "3176:53-2%0216515:62-0"
                }
        }
        xboxInfo = [xboxData]
        mapperdata.setBesAttention_MapperData(len(xboxInfo), xboxInfo)
        self.t.xboxstub.setMapper(mapperdata)
        
        self.t.feedas.setGflag("enable_feednnnsq")
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                                        "new_predict_phases[phase_name=unified_predict_phase]." + 
                                            "models[model_name=feednnnsq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
                "gid_conf[1].stra_desc[name=data_prepare].plugin_desc[plugin_name=send_predictor_async].alive", "1")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
                "gid_conf[1].stra_desc[name=data_prepare].plugin_desc[plugin_name=recv_predictor_async_new].alive", "1")
        confdict = {"DYNC_enable_feednnnsq": "1",
                    "DYNC_feedproxy_switch": "1"}
        self.t.feedas.setConfsValue("switches", **confdict)

        feedproxydata = FeedAsFeedProxyStubData()
        update = [{"idea_id": 111, "bid": 100, "ad_type": 4, "q_value": 20000},
                  {"idea_id": 222, "bid": 100, "ad_type": 4, "q_value": 20000},
                  {"idea_id": 333, "bid": 100, "ad_type": 4, "q_value": 20000}]
        feedproxydata.setAd(len(update), update)

        self.t.feedproxystub.setFPData(feedproxydata)
        results = [{"instance_error_no": 0, "instance_results": [
                       {"q_error_no": 0, "q_name": "feednnnsq", "q": 0.222, "pv": 1, "is_pv_conf": False}]},
                   {"instance_error_no": 0, "instance_results": [
                       {"q_error_no": 0, "q_name": "feednnnsq", "q": 0.233, "pv": 1, "is_pv_conf": False}]},
                   {"instance_error_no": 0, "instance_results": [
                       {"q_error_no": 0, "q_name": "feednnnsq", "q": 0.244, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setFeednnnsqData(results)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "im_res_print:feed_attention_short_attentions[男频_同人_玄幻] feed_attention_video[喜剧片%02战争片]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testBesClkConvProfileFea(self):
        """
        test bes clk conv profile fea
        """
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_set_no_upin_srcids", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_add_user_xbox_center", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_attention_xbox", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_clk_conv_profile_xbox", "1")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_clk_conv_profile_xbox_srcids", "1251")
        self.t.feedas.ModifyConfByCfmod("global_params", "novel_scene_srcids", "1251")
        self.t.feedas.ModifyConfByCfmod("global_params", "feednnnsq_srcids", "1251")

        mapperdata = FeedAsXboxStubData()
        xboxData = {
                "status":"0",
                "result_status":"0",
                "result":{
                    "bes_clk_conv_profile_day30":
                        "1-0|710:1-0|32687435:1-0|263200149430:1-0|%20:1-0|16542:1-0|7189450:1-0|"+
                        "dd178b90_cpr:1-0|107120:1-0|13:1-0|dd178b90:1-0|4:1-0|60990876:1-0|200805:1-0",
                    "bes_clk_conv_profile_day7": "-", \
                    "bes_refresh_state": "1", "bes_refresh_count": "10", \
                    "bes_category_profile": "10%023%022%0210", "bes_site_profile": "百度视频%0225%026", \
                    "bes_feed_attention_video": "喜剧片%02战争片", "bes_feed_attention_short_attentions": "男频_同人_玄幻", \
                    "bes_realtime_total_status": "123-2", \
                    "bes_realtime_ideaid_status": "72480628588:1-0%0270611234838:1-0", \
                    "bes_realtime_mtid_status": "3176:53-2%0216515:62-0"
                }
        }
        xboxInfo = [xboxData]
        mapperdata.setBesClkConvProfile_MapperData(len(xboxInfo), xboxInfo)
        self.t.xboxstub.setMapper(mapperdata)

        self.t.feedas.setGflag("enable_feednnnsq")
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                                        "new_predict_phases[phase_name=unified_predict_phase]." +
                                        "models[model_name=feednnnsq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[1].stra_desc[name=data_prepare].plugin_desc[plugin_name=send_predictor_async].alive", "1")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[1].stra_desc[name=data_prepare].plugin_desc[plugin_name=recv_predictor_async_new].alive", "1")
        confdict = {"DYNC_enable_feednnnsq": "1",
                    "DYNC_feedproxy_switch": "1"}
        self.t.feedas.setConfsValue("switches", **confdict)
        feedproxydata = FeedAsFeedProxyStubData()
        update = [{"idea_id": 111, "bid": 100, "ad_type": 4, "q_value": 20000},
                  {"idea_id": 222, "bid": 100, "ad_type": 4, "q_value": 20000},
                  {"idea_id": 333, "bid": 100, "ad_type": 4, "q_value": 20000}]
        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)
        results = [{"instance_error_no": 0, "instance_results": [
                       {"q_error_no": 0, "q_name": "feednnnsq", "q": 0.222, "pv": 1, "is_pv_conf": False}]},
                   {"instance_error_no": 0, "instance_results": [
                       {"q_error_no": 0, "q_name": "feednnnsq", "q": 0.233, "pv": 1, "is_pv_conf": False}]},
                   {"instance_error_no": 0, "instance_results": [
                       {"q_error_no": 0, "q_name": "feednnnsq", "q": 0.244, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setFeednnnsqData(results)
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "bes_clk_conv_total_profile_day30:[1-0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "bes_clk_conv_cmatch_profile_day30:[710:1-0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "bes_clk_conv_userid_profile_day30:[32687435:1-0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "bes_clk_conv_ideaid_profile_day30:[263200149430:1-0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "bes_clk_conv_title_profile_day30:[%20:1-0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "bes_clk_conv_mtid_profile_day30:[16542:1-0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "bes_clk_conv_tu_profile_day30:[7189450:1-0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "bes_clk_conv_cn_profile_day30:[dd178b90_cpr:1-0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "bes_clk_conv_mediaid_profile_day30:[107120:1-0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "bes_clk_conv_mediacategory_profile_day30:[13:1-0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "bes_clk_conv_appsid_profile_day30:[dd178b90:1-0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "bes_clk_conv_transtype_profile_day30:[4:1-0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "bes_clk_conv_subject_profile_day30:[60990876:1-0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "bes_clk_conv_megtrade_profile_day30:[200805:1-0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "bes_clk_conv_total_profile_day7:[-]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "bes_clk_conv_cmatch_profile_day7:[-]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "bes_clk_conv_userid_profile_day7:[-]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "bes_clk_conv_ideaid_profile_day7:[-]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "bes_clk_conv_title_profile_day7:[-]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "bes_clk_conv_mtid_profile_day7:[-]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "bes_clk_conv_tu_profile_day7:[-]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "bes_clk_conv_cn_profile_day7:[-]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "bes_clk_conv_mediaid_profile_day7:[-]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "bes_clk_conv_mediacategory_profile_day7:[-]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "bes_clk_conv_appsid_profile_day7:[-]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "bes_clk_conv_transtype_profile_day7:[-]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "bes_clk_conv_subject_profile_day7:[-]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "bes_clk_conv_megtrade_profile_day7:[-]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testBesClkConvProfileShitu(self):
        """
        test bes clk conv profile shitu
        """
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_set_no_upin_srcids", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_add_user_xbox_center", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_attention_xbox", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_conv_clk_profile_day30_shitu", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_clk_conv_profile_xbox", "1")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_clk_conv_profile_xbox_srcids", "1251")
        self.t.feedas.ModifyConfByCfmod("global_params", "novel_scene_srcids", "1251")
        self.t.feedas.ModifyConfByCfmod("global_params", "feednnnsq_srcids", "1251")

        mapperdata = FeedAsXboxStubData()
        xboxData = {
                "status":"0",
                "result_status":"0",
                "result":{
                    "bes_clk_conv_profile_day30":
                        "1-0|710:1-0|32687435:1-0|263200149430:1-0|%20:1-0|16542:1-0|7189450:1-0|"+
                        "dd178b90_cpr:1-0|107120:1-0|13:1-0|dd178b90:1-0|4:1-0|60990876:1-0|200805:1-0",
                    "bes_clk_conv_profile_day7": "-", \
                    "bes_refresh_state": "1", "bes_refresh_count": "10", \
                    "bes_category_profile": "10%023%022%0210", "bes_site_profile": "百度视频%0225%026", \
                    "bes_feed_attention_video": "喜剧片%02战争片", "bes_feed_attention_short_attentions": "男频_同人_玄幻", \
                    "bes_realtime_total_status": "123-2", \
                    "bes_realtime_ideaid_status": "72480628588:1-0%0270611234838:1-0", \
                    "bes_realtime_mtid_status": "3176:53-2%0216515:62-0"
                }
        }
        xboxInfo = [xboxData]
        mapperdata.setBesClkConvProfile_MapperData(len(xboxInfo), xboxInfo)
        self.t.xboxstub.setMapper(mapperdata)
        self.t.feedas.setGflag("enable_feednnnsq")
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                                        "new_predict_phases[phase_name=unified_predict_phase]." +
                                        "models[model_name=feednnnsq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[1].stra_desc[name=data_prepare].plugin_desc[plugin_name=send_predictor_async].alive", "1")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[1].stra_desc[name=data_prepare].plugin_desc[plugin_name=recv_predictor_async_new].alive", "1")
        confdict = {"DYNC_enable_feednnnsq": "1",
                    "DYNC_feedproxy_switch": "1"}
        self.t.feedas.setConfsValue("switches", **confdict)
        feedproxydata = FeedAsFeedProxyStubData()
        update = [{"idea_id": 111, "bid": 100, "ad_type": 4, "q_value": 20000},
                  {"idea_id": 222, "bid": 100, "ad_type": 4, "q_value": 20000},
                  {"idea_id": 333, "bid": 100, "ad_type": 4, "q_value": 20000}]
        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)
        results = [{"instance_error_no": 0, "instance_results": [
                       {"q_error_no": 0, "q_name": "feednnnsq", "q": 0.222, "pv": 1, "is_pv_conf": False}]},
                   {"instance_error_no": 0, "instance_results": [
                       {"q_error_no": 0, "q_name": "feednnnsq", "q": 0.233, "pv": 1, "is_pv_conf": False}]},
                   {"instance_error_no": 0, "instance_results": [
                       {"q_error_no": 0, "q_name": "feednnnsq", "q": 0.244, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setFeednnnsqData(results)
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "set_bes_conv_clk_profile_day30_asplog succeed. "\
            "mtid[16542:1-0] cmatch[710:1-0] ideaid[263200149430:1-0] "\
            "cn[dd178b90_cpr:1-0] transtype[4:1-0] total[1-0] "\
            "mediacategory[13:1-0] title[%20:1-0] userid[32687435:1-0] "\
            "appsid[dd178b90:1-0] megtrade[200805:1-0] tu[7189450:1-0] "\
            "mediaid[107120:1-0] subject[60990876:1-0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


