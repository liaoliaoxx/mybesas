#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: gaojingwei
@copyright: Baidu Inc
@date: 2018.06.07
"""
from lib.feedasmodule.feedas_import import *
from lib.requestlib.request_import import *
import time

class TestFeedProxyRequest(FeedAsCase):
    """
    feedproxy request
    """
    OWNER = "gaojingwei"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = ['testBesBudgetLog']

    def setUp(self):
        """公用配置等可在这里写"""

        request = Request1251()
        self.t.feedas.setConfsValue("imas_tester", **request.get())
        # switches
        confdict = {
            "DYNC_component_mt": "1",
            "DYNC_use_adrest":"1",
            "DYNC_adrest_log":"1",
            "DYNC_move_downgrade_to_filter":"1",
            "DYNC_mt_mulit_size_info":"1",
            "DYNC_add_mt_whitelist_new":"1",
            "DYNC_update_newstyle_mt_filter":"1",
            "DYNC_fix_src_mt_newstyle":"1",
            "DYNC_enable_bes_base_mt_whitelist":"1",
            "DYNC_enable_bes_call_to_action":"1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)


    def testFeedProxySwitch(self):
        """测试FeedProxy开关"""
        confdict = {"DYNC_feedproxy_switch":"1"}
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("enable_feedproxy", "yes")

        feedproxydata = FeedAsFeedProxyStubData() 
        update = [{"idea_id":111, "bid":4200, "ad_type":188},
                  {"idea_id":222, "bid":2, "ad_type":188},
                  {"idea_id":333, "bid":2, "ad_type":188}]
        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)
        
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "feedproxy is go on"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "proxy_res=3"
        AssertTrue(self.t.checker.checkNoticeLogfromStr(exp_str))


    def testPicsSignAFD(self):
        """测试FeedProxy Richq V5开关"""
        request = Request1288()
        self.t.feedas.setConfsValue("imas_tester", **request.get())
        self.t.feedas.ModifyConfByCfmod("freq_control" \
            , "src_conf[src_id=1288].is_transfer_pics_sign", 1) 
        confdict = {
            "DYNC_feedproxy_switch":"1",
            "DYNC_fdmc_id_pics_sign_change":"1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("enable_feedproxy", "yes")
        feedproxydata = FeedAsFeedProxyStubData()
        update = [
            {"idea_id": 10, "winfo_id": 11, "user_id": 12, "plan_id": 13, "pics_sign":"10;12;1111111111111111111111111111111111111111111111111111111111111111"},
        ]
        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "src_id[1288] is_transfer_pics_sign is [1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def testBlackLookLike1(self):
        """测试配置了pa_feature_from_kaiwu4nad的src能返回并处理闪投特征并发送给feedproxy"""
        confdict = {
                    "DYNC_pa_feature_from_kaiwu4nad":"1",
                    "DYNC_pa_openid_property_from_kaiwu4nad":"1",
                    "DYNC_looklike_black_srcids_on":"1",
                    "DYNC_feedproxy_switch":"1",
                    "DYNC_close_pa_rt_tags_on":"1",
                   }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("global_params", "looklike_black_srcids", "1251")
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "src_id[1251] not in looklike_black_srcids"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "zhushi_close_pa_rt_tags_on"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
  
    def testBlackLookLike2(self):
        """测试配置了pa_feature_from_kaiwu4nad的src能返回并处理闪投特征并发送给feedproxy"""
        confdict = {
                    "DYNC_pa_feature_from_kaiwu4nad":"1",
                    "DYNC_pa_openid_property_from_kaiwu4nad":"1",
                    "DYNC_looklike_black_srcids_on":"1",
                    "DYNC_feedproxy_switch":"1",
                    "DYNC_close_pa_rt_tags_on":"1",
                   }
        self.t.feedas.setConfsValue("switches", **confdict)
        #self.t.feedas.ModifyConfByCfmod("global_params", "looklike_black_srcids", "1251")
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "src_id[1251] not in looklike_black_srcids"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "zhushi_close_pa_rt_tags_on"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
    
    def testFeedproxyReadTimeout2(self):
        """test feedproxy read_timeout new"""
        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":1,
            "passport":987654321,
            "refer":"https://xianzhao.refer",
                "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                    "wnettype:2;ua:liuxianzhao_ua_11;" \
                    "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                    "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        confdict = {
            "DYNC_feedas_add_timeout":"1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "[create_rpc_channel] Feedproxy handler set read timeout: 10000 ms"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testFeedproxyReadTimeoutIsp(self):
        """test feedproxy read_timeout isp"""
        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                                                 '{"key":"refresh_count","value":"5"},' \
                                                 '{"key":"min_cpm", "value":"5100"},' \
                                                 '{"key":"fenrun_1301","value_list":[' \
                                                     '{"key":"wi","value":"1250_wi"},' \
                                                     '{"key":"fn","value":"1250_fn"},' \
                                                     '{"key":"ctk","value":"1250_ctk"},' \
                                                     '{"key":"tu","value":"13011301"},' \
                                                     '{"key":"tm","value":"1250_tm"},' \
                                                     '{"key":"acid","value":"1250_acid"},' \
                                                     '{"key":"sdk_v","value":"1250_sdkv"},' \
                                                     '{"key":"ssp","value":"1250_ssp"},' \
                                                     '{"key":"td","value":"1250_td"},' \
                                                     '{"key":"ch","value":"1250_ch"},' \
                                                     '{"key":"nttp","value":"1250_nttp"},' \
                                                     '{"key":"app_sid","value":"appsid1302"}]}'\
                                                 ']}'
        confdict = {
            "src_num":1,
            "src_id_0":1301,
            "req_num_0":1,
            "passport":987654321,
            "refer":"https://xianzhao.refer",
                "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                    "wnettype:2;ua:liuxianzhao_ua_11;" \
                    "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                    "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        confdict = {
            "DYNC_feedas_add_timeout":"1",
            "DYNC_timeout_support_isp":"1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "[create_rpc_channel] Feedproxy handler set read timeout: 10000 ms"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get feedproxy timeout config is 10000"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "config_src_id, src_id[1301] in src_list and isp[tc] equal"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def to_utf8(self, str):
        """将一个gbk字符串转换为utf8"""
        str_unicode = str.decode('gbk')
        return str_unicode.encode('utf-8')

    def testDeliverBesLevelToFeedbs(self):
        """ test deliver bes_level to feedbs"""
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_feedproxy_switch", "1")
        self.t.feedas.setGflag("enable_feedproxy", "yes")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_level_frame_srcids", "1251")
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "deliver bes_level[0] to feedbs"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testDeliverBrandidToFeedbs3(self):
        """test deliver brand_id to feedbs"""
        confdict = {
            "src_num": 1,
            "src_id_0": 1251,
            "req_num_0": 1,
            "passport": 987654321,
            "baidu_id": "9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data": '{"data_type":"feedas","trans_info_list":'\
                    '[{"key":"android_id","value":"test_android_id"},'\
                    '{"key":"device_id","value":"12345678901234567890123456789012"},'\
                    '{"key":"os_version","value":"6.2"},{"key":"mobile_model","value":"MHA-AL00"}]}',
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                    "wnettype:2;ua:liuxianzhao_ua_11;" \
                    "wosid:2;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                    "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        device_brand_format_dict = DeviceBrandFormatDict()
        device_brand_format_dict.append(**{"device_brand": "HWI-AL00", "device_brand_id": "3", "device_price_id": "2"})
        self.t.feedas.setReloadFile(DeviceBrandFormatDict, device_brand_format_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "[make_feedproxy_request] device_brand[MHA-AL00] format brand_id[10] price_id[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testDeliverBrandidToFeedbs4(self):
        """test deliver brand_id to feedbs"""
        confdict = {
            "src_num": 1,
            "src_id_0": 1251,
            "req_num_0": 1,
            "passport": 987654321,
            "baidu_id": "9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data": '{"data_type":"feedas","trans_info_list":'\
                    '[{"key":"android_id","value":"test_android_id"},'\
                    '{"key":"device_id","value":"12345678901234567890123456789012"},'\
                    '{"key":"os_version","value":"6.2"},{"key":"mobile_model","value":"MHA-AL00"}]}',
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                    "wnettype:2;ua:liuxianzhao_ua_11;" \
                    "wosid:2;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                    "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        device_brand_format_dict = DeviceBrandFormatDict()
        device_brand_format_dict.append(**{"device_brand": "MHA-AL00", "device_brand_id": "3", "device_price_id": "2"})
        self.t.feedas.setReloadFile(DeviceBrandFormatDict, device_brand_format_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "[make_feedproxy_request] device_brand[MHA-AL00] format brand_id[3] price_id[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        #exp_str = "im_res_print set mobile_info[6.2|3|2]"
        #AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testDeliverBrandidToFeedbs5(self):
        """test deliver brand_id to feedbs"""
        confdict = {
            "src_num": 1,
            "src_id_0": 1251,
            "req_num_0": 1,
            "passport": 987654321,
            "baidu_id": "9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data": '{"data_type":"feedas","trans_info_list":'\
                    '[{"key":"android_id","value":"test_android_id"},'\
                    '{"key":"device_id","value":"12345678901234567890123456789012"},'\
                    '{"key":"os_version","value":"6.2"},{"key":"mobile_model","value":"MHA-AL00"}]}',
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                    "wnettype:2;ua:liuxianzhao_ua_11;" \
                    "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                    "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        device_brand_format_dict = DeviceBrandFormatDict()
        device_brand_format_dict.append(**{"device_brand": "MHA-AL00", "device_brand_id": "3", "device_price_id": "2"})
        self.t.feedas.setReloadFile(DeviceBrandFormatDict, device_brand_format_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "[make_feedproxy_request] device_brand[MHA-AL00] format brand_id[0] price_id[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testFeedproxyReadTimeoutCondition(self):
        """test feedproxy read_timeout condition"""
        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"refresh_state","value":"7"}, ' \
                                                 '{"key":"refresh_count","value":"5"},' \
                                                 '{"key":"min_cpm", "value":"5100"},' \
                                                 '{"key":"fenrun_1301","value_list":[' \
                                                     '{"key":"wi","value":"1250_wi"},' \
                                                     '{"key":"fn","value":"1250_fn"},' \
                                                     '{"key":"ctk","value":"1250_ctk"},' \
                                                     '{"key":"tu","value":"13011301"},' \
                                                     '{"key":"tm","value":"1250_tm"},' \
                                                     '{"key":"acid","value":"1250_acid"},' \
                                                     '{"key":"sdk_v","value":"1250_sdkv"},' \
                                                     '{"key":"ssp","value":"1250_ssp"},' \
                                                     '{"key":"td","value":"1250_td"},' \
                                                     '{"key":"ch","value":"1250_ch"},' \
                                                     '{"key":"nttp","value":"1250_nttp"},' \
                                                     '{"key":"app_sid","value":"appsid1302"}]}'\
                                                 ']}'
        confdict = {
            "src_num":1,
            "src_id_0":1301,
            "req_num_0":1,
            "passport":987654321,
            "refer":"https://xianzhao.refer",
                "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                    "wnettype:2;ua:liuxianzhao_ua_11;" \
                    "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                    "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        confdict = {
            "DYNC_feedas_add_timeout":"1",
            "DYNC_timeout_support_isp":"1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "[create_rpc_channel] Feedproxy handler set read timeout: 10000 ms"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get feedproxy timeout config is 10000"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "config_src_id, src_id[1301] in src_list and condition[7] equal"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def testFeedproxyColdHotSortqTrans(self):
        """测试统一排序因子透传字段"""

        confdict = {
            "DYNC_simulation_pblog": "1",
            "DYNC_simulation_exp_log": "1",
            "DYNC_enable_add_bes_unifide_sortq":"1",
            "DYNC_enable_add_bes_unifide_sortq_simulation":"1",
            "DYNC_enable_add_bes_unifide_sortq_asp":"1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        # set feedproxy stub
        feedproxydata = FeedAsFeedProxyStubData()
        update = [{"ad_type": 4, "mt_id": 3176, "user_id":18367347, "bid_type": 2, 
                    "winfo_id": 18367347, "plan_id": 18367347, "bid": 300, "idea_id": 18367347,  
                    "unit_id": 18367347, 
                    "general_trans_info":{"cold_hot_adv_sortq": 12.34}}]

        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)

        self.t.feedas.restart()
        self.t.tester.sendReq('')

        # 数据透传
        exp_str = "feedproxy get cold_hot_adv_sortq[12.34]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # simulation
        exp_str = "unitid[18367347] set cold_hot_adv_sortq[12.34] to simu log"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testFeedproxyProjectId(self):
        """project_id"""

        confdict = {
            "DYNC_simulation_pblog": "1",
            "DYNC_bes_pack_src_adv_add_adv_cmatch_exp":"1", # temp fix
            "DYNC_enable_add_bes_unifide_sortq":"1",
            "DYNC_enable_add_bes_unifide_sortq_simulation":"1",
            "DYNC_enable_add_bes_unifide_sortq_asp":"1",
            "DYNC_enable_project_id":"1",
            "DYNC_enable_sonar_trace":"1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("enable_sonar_trace")
        
        self.t.feedas.ModifyConfByCfmod("style_plugin", "style_stage_desc[stage_name=pv_prepare]."
                "style_strategy_desc[strategy_name=truncate]."
                "style_plugin_desc[plugin_name=multiadvlist_pv_truncate].alive", 0)

        # set feedproxy stub
        feedproxydata = FeedAsFeedProxyStubData()
        update = [{"ad_type": 4, "mt_id": 3176, "user_id":18367347, "bid_type": 2, 
                    "winfo_id": 18367347, "plan_id": 18367347, "bid": 300, "idea_id": 18367347,  
                    "unit_id": 18367347, 
                    "general_trans_info":{"cold_hot_adv_sortq": 12.34, "project_id":123}}]

        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)

        self.t.feedas.restart()
        self.t.tester.sendReq('')

        exp_str = "[parse_feedproxy_response] feedproxy get project_id[123]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[pack_ad_res_field] adv[18367347] ad project_id[123]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "setup"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testFeedproxyProjectIdTianlu(self):
        """project_id lianlu"""

        confdict = {
            "DYNC_simulation_pblog": "1",
            "DYNC_bes_pack_src_adv_add_adv_cmatch_exp":"1", # temp fix
            "DYNC_enable_add_bes_unifide_sortq":"1",
            "DYNC_enable_add_bes_unifide_sortq_simulation":"1",
            "DYNC_enable_add_bes_unifide_sortq_asp":"1",
            "DYNC_enable_project_id":"1",
            "DYNC_enable_sonar_trace":"1",
            "DYNC_bes_tianlu_add_projecti_id":"1",
            "DYNC_enable_ad_extra_info_add_dca_product_ids":"1",
            "DYNC_enable_asp_log_add_dca_product_ids":"1",
            "DYNC_enable_duxiaodian_order_optimize":"1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("enable_sonar_trace")
        
        self.t.feedas.ModifyConfByCfmod("style_plugin", "style_stage_desc[stage_name=pv_prepare]."
                "style_strategy_desc[strategy_name=truncate]."
                "style_plugin_desc[plugin_name=multiadvlist_pv_truncate].alive", 0)

        # set feedproxy stub
        feedproxydata = FeedAsFeedProxyStubData()
        update = [{"ad_type": 4, "mt_id": 3176, "user_id":18367347, "bid_type": 2, 
                    "winfo_id": 18367347, "plan_id": 18367347, "bid": 300, "idea_id": 18367347,  
                    "unit_id": 18367347, 
                    "general_trans_info":{"cold_hot_adv_sortq": 12.34, "project_id":123,
                                        "product_ids":"18273891,8271398723,2837198237,7319273981"},
                    }]

        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)

        product_id_print_blacklist_dict = DcaProductIdPrintBlacklistDict()
        product_id_print_blacklist_dict.append(**{"dca_unitid": 2973017})
        self.t.feedas.setReloadFile(DcaProductIdPrintBlacklistDict, product_id_print_blacklist_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq('')

        exp_str = "[parse_feedproxy_response] feedproxy get project_id[123]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[pack_ad_res_field] adv[18367347] ad project_id[123]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[pack_feedas_adv_ext_pb] ad_extra_info_pb set project_id[123], adv[18367347]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
    
        exp_str = "ad_extra_info_pb pa_feed_adv_info.dca_product_list[18273891_8271398723_2837198237]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testFeedproxyPlanOpenFlag(self):
        """test FeedproxyPlanOpenFlag"""

        confdict = {
            "DYNC_simulation_pblog": "1",
            "DYNC_bes_pack_src_adv_add_adv_cmatch_exp":"1", # temp fix
            "DYNC_enable_add_bes_unifide_sortq":"1",
            "DYNC_enable_add_bes_unifide_sortq_simulation":"1",
            "DYNC_enable_add_bes_unifide_sortq_asp":"1",
            "DYNC_enable_project_id":"1",
            "DYNC_enable_project_id_k_log": "1",
            "DYNC_enable_sonar_trace":"1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("enable_sonar_trace")
        
        self.t.feedas.ModifyConfByCfmod("style_plugin", "style_stage_desc[stage_name=pv_prepare]."
                "style_strategy_desc[strategy_name=truncate]."
                "style_plugin_desc[plugin_name=multiadvlist_pv_truncate].alive", 0)

        # set feedproxy stub
        feedproxydata = FeedAsFeedProxyStubData()
        update = [{"ad_type": 4, "mt_id": 3176, "user_id":18367347, "bid_type": 2, 
                    "winfo_id": 18367347, "plan_id": 18367347, "bid": 300, "idea_id": 18367347,  
                    "unit_id": 18367347, 
                    "general_trans_info":{"cold_hot_adv_sortq": 12.34, "project_id":123, 
                        "plan_open_flag":8}}]

        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)

        self.t.feedas.restart()
        self.t.tester.sendReq('')

        exp_str = "[parse_feedproxy_response] feedproxy get project_id[123]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[pack_ad_res_field] adv[18367347] ad project_id[123]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[parse_feedproxy_response] feedproxy get plan_open_flag[8]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "[build_rcv_url_k] kfield add pri[123] adv_data.plan_open_flag[8]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testFeedproxyPlanOpenFlagPrdApr(self):
        """test testFeedproxyPlanOpenFlagPrdApr"""

        confdict = {
            "DYNC_simulation_pblog": "1",
            "DYNC_bes_pack_src_adv_add_adv_cmatch_exp":"1", # temp fix
            "DYNC_enable_add_bes_unifide_sortq":"1",
            "DYNC_enable_add_bes_unifide_sortq_simulation":"1",
            "DYNC_enable_add_bes_unifide_sortq_asp":"1",
            "DYNC_enable_project_id":"1",
            "DYNC_enable_project_id_k_log": "1",
            "DYNC_enable_sonar_trace":"1",
            "DYNC_k_field_aix_pitcher":"1",
            "DYNC_k_field_project_id":"1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("enable_sonar_trace")
        
        self.t.feedas.ModifyConfByCfmod("style_plugin", "style_stage_desc[stage_name=pv_prepare]."
                "style_strategy_desc[strategy_name=truncate]."
                "style_plugin_desc[plugin_name=multiadvlist_pv_truncate].alive", 0)

        # set feedproxy stub
        feedproxydata = FeedAsFeedProxyStubData()
        update = [{"ad_type": 4, "mt_id": 3176, "user_id":18367347, "bid_type": 2, 
                    "winfo_id": 18367347, "plan_id": 18367347, "bid": 300, "idea_id": 18367347,  
                    "unit_id": 18367347, 
                    "general_trans_info":{"cold_hot_adv_sortq": 12.34, "project_id":123, 
                        "plan_open_flag":24}}]

        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)

        self.t.feedas.restart()
        self.t.tester.sendReq('')

        exp_str = "[parse_feedproxy_response] feedproxy get project_id[123]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[pack_ad_res_field] adv[18367347] ad project_id[123]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[parse_feedproxy_response] feedproxy get plan_open_flag[24]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[build_rcv_url_k] kfield add apr[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "kfield add prd[123]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testSdpaProductToKlog(self):
        """test SdpaProductToKlog"""

        confdict = {
            "DYNC_simulation_pblog": "1",
            "DYNC_bes_pack_src_adv_add_adv_cmatch_exp":"1", # temp fix
            "DYNC_enable_add_bes_unifide_sortq":"1",
            "DYNC_enable_add_bes_unifide_sortq_simulation":"1",
            "DYNC_enable_add_bes_unifide_sortq_asp":"1",
            "DYNC_enable_project_id":"1",
            "DYNC_enable_product_id_bstype_k_log": "1",
            "DYNC_enable_duxiaodian_order_optimize": "1",
            "DYNC_enable_sonar_trace":"1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("enable_sonar_trace")
        
        self.t.feedas.ModifyConfByCfmod("style_plugin", "style_stage_desc[stage_name=pv_prepare]."
                "style_strategy_desc[strategy_name=truncate]."
                "style_plugin_desc[plugin_name=multiadvlist_pv_truncate].alive", 0)

        # set feedproxy stub
        feedproxydata = FeedAsFeedProxyStubData()
        update = [{"ad_type": 4, "mt_id": 3176, "user_id":18367347, "bid_type": 2, 
                    "winfo_id": 18367347, "plan_id": 18367347, "bid": 300, "idea_id": 18367347,  
                    "unit_id": 18367347, "bstype": 7, 
                    "general_trans_info":{"cold_hot_adv_sortq": 12.34, "project_id":123, 
                        "plan_open_flag":8, "product_ids":"18273891,8271398723,2837198237,7319273981"}}]

        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)

        self.t.feedas.restart()
        self.t.tester.sendReq('')

        exp_str = "kfield add sdpa product id: sdp[18273891]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "kfield add bstype: btp[7]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testBesBudgetLog(self):
        """testBesBudgetLog"""

        confdict = {
            "DYNC_simulation_pblog": "1",
            "DYNC_bes_pack_src_adv_add_adv_cmatch_exp":"1", # temp fix
            "DYNC_enable_add_bes_unifide_sortq": "1",
            "DYNC_enable_add_bes_unifide_sortq_simulation": "1",
            "DYNC_enable_add_bes_unifide_sortq_asp": "1",
            "DYNC_enable_sonar_trace": "1",
            "DYNC_as_proxy_interactive_optimize": "1",
            "DYNC_move_budget_control_forward": "1",
            "DYNC_bes_budget_info_log": "1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("enable_sonar_trace")
        
        self.t.feedas.ModifyConfByCfmod("style_plugin", "style_stage_desc[stage_name=pv_prepare]."
                "style_strategy_desc[strategy_name=truncate]."
                "style_plugin_desc[plugin_name=multiadvlist_pv_truncate].alive", 0)

        # set feedproxy stub
        feedproxydata = FeedAsFeedProxyStubData()
        update = [{"ad_type": 4, "mt_id": 3176, "user_id":18367347, "bid_type": 2, 
                    "winfo_id": 18367347, "plan_id": 18367347, "bid": 300, "idea_id": 18367347,  
                    "unit_id": 18367347, "user_feed_budget":20000, "user_total_consume": 8000, 
                    "plan_feed_budget": 9000, "plan_total_consume": 6000, 
                    "general_trans_info":{"cold_hot_adv_sortq": 12.34}}]

        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)

        self.t.feedas.restart()
        self.t.tester.sendReq('')

        exp_str = "[pack_ad_res_field] feed_budget_info:1,20000,8000,9000,6000,0,0,16777215,0,0,0.00,1.00,0.00,"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
    def testFeedproxyOpenFlagTianlu(self):
        """open_flag lianlu"""
        confdict = {
            "DYNC_simulation_pblog": "1",
            "DYNC_multiadvlist_strategy":"1",
            "DYNC_bes_pack_src_adv_add_adv_cmatch_exp":"1", # temp fix
            "DYNC_enable_add_bes_unifide_sortq":"1",
            "DYNC_enable_add_bes_unifide_sortq_simulation":"1",
            "DYNC_enable_add_bes_unifide_sortq_asp":"1",
            "DYNC_enable_project_id":"1",
            "DYNC_enable_sonar_trace":"1",
            "DYNC_enable_ad_extra_info_add_dca_product_ids":"1",
            "DYNC_enable_asp_log_add_dca_product_ids":"1",
            "DYNC_enable_duxiaodian_order_optimize":"1",
            "DYNC_bes_openflag_info_print":"1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("enable_sonar_trace")
        
        self.t.feedas.ModifyConfByCfmod("style_plugin", "style_stage_desc[stage_name=pv_prepare]."
                "style_strategy_desc[strategy_name=truncate]."
                "style_plugin_desc[plugin_name=multiadvlist_pv_truncate].alive", 0)

        # set feedproxy stub
        feedproxydata = FeedAsFeedProxyStubData()
        update = [{"ad_type": 4, "mt_id": 3176, "user_id":18367347, "bid_type": 2, 
                    "winfo_id": 18367347, "plan_id": 18367347, "bid": 300, "idea_id": 18367347,  
                    "unit_id": 18367347, 
                    "general_trans_info":{"cold_hot_adv_sortq": 12.34, "project_id":123,
                                        "product_ids":"18273891,8271398723,2837198237,7319273981"},
                    }]

        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)

        product_id_print_blacklist_dict = DcaProductIdPrintBlacklistDict()
        product_id_print_blacklist_dict.append(**{"dca_unitid": 2973017})
        self.t.feedas.setReloadFile(DcaProductIdPrintBlacklistDict, product_id_print_blacklist_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq('')

        exp_str = "ad_extra_info_pb set open_flag[0], adv[18367347]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
    
        exp_str = "kfield add opf[0] adv_data.open_flag[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

