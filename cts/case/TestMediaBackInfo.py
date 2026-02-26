#!/usr/bin/env python
# -*- coding: gbk -*-
"""
unit test for media_back_info to asp log

@author: dingchunying
@copyright: Baidu Inc
@date: 2023.03.13
"""
from lib.feedasmodule.feedas_import import FeedAsCase
from lib.feedasmodule.feedas_import import AssertTrue
from lib.feedasmodule.feedas_import import AssertFalse

class TestMediaBackInfo(FeedAsCase):
    """
    TestMediaBackInfo
    """
    OWNER = "dingchunying"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """ set up """
        confdict = {
            "DYNC_enable_media_back_info":"1",
            "general_trans_data": "{\"data_type\":\"feedas\",\"trans_info_list\":["
                                  "{\"key\":\"tu\", \"value\":\"test_tu\"},"
                                  "{\"key\":\"refresh_count\",\"value\":\"5\"},"
                                  "{\"key\":\"app_sid\", \"value\":\"test_appsid\"},"
                                  "{\"key\":\"qmtimeonce\",\"value\":\"500\"},"
                                  "{\"key\":\"qmtimeday\",\"value\":\"5000\"},"
                                  "{\"key\":\"datime\",\"value\":\"1585024908941\"},"
                                  "{\"key\":\"astime\",\"value\":\"1677813054273\"}"
                                  "]}"
        }
        self.t.feedas.setConfsValue("switches", **confdict)

    def testMediaBackInfo(self):
        """testMediaBackInfo"""
        # switches
        confdict = {
            "src_num":1,
            "src_id_0":1092,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data": "{\"data_type\":\"feedas\",\"trans_info_list\":["
                                  "{\"key\":\"tu\", \"value\":\"test_tu\"},"
                                  "{\"key\":\"refresh_count\",\"value\":\"5\"},"
                                  "{\"key\":\"app_sid\", \"value\":\"test_appsid\"},"
                                  "{\"key\":\"qmtimeonce\",\"value\":\"500\"},"
                                  "{\"key\":\"qmtimeday\",\"value\":\"5000\"},"
                                  "{\"key\":\"datime\",\"value\":\"1585024908941\"},"
                                  "{\"key\":\"astime\",\"value\":\"1677813054273\"}"
                                  "]}",
            "request_time":12345678
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        
        confdict = {
            "DYNC_enable_media_back_info":"1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "aspreq_data.qmtimeonce =[500] from general_trans_data"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "aspreq_data.qmtimeday =[5000] from general_trans_data"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "aspreq_data.datime =[1585024908941] from general_trans_data"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "aspreq_data.astime =[1677813054273] from general_trans_data"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "im_res_print media_back_info_log:" + \
        " qmtimeonce[500], qmtimeday[5000], astime[1677813054273], datime[1585024908941]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testQmBackInfo(self):
        """testQmBackInfo"""
        # media_attribute = b'*\x05\x10\x01*\x01t'
        # cm::CompetitorInfo* comp_info;
        # comp_info = media_attribute.add_comp_info();
        # comp_info->set_price(1);
        # comp_info->set_title("t");
        # comp_info->set_competitor(476993744);
        # std::string str_media_attribute_base64;
        # media_attribute.SerializeToString(&str_media_attribute);
        # std::string media_attribute_ch_64;
        # base::Base64Decode(media_attribute_ch, &media_attribute_ch_64);

        media_attribute = "**t"
        media_attribute_base64 = "KgUQASoBdA=="

        confdict = {
            "src_num":1,
            "src_id_0":1092,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data": "{\"data_type\":\"feedas\",\"trans_info_list\":["
                                  "{\"key\":\"tu\", \"value\":\"14081408\"},"
                                  "{\"key\":\"refresh_count\",\"value\":\"5\"},"
                                  "{\"key\":\"app_sid\", \"value\":\"1251_appsid\"},"
                                  "{\"key\":\"media_attribute\", \"value\":\"%s\"},"
                                  "{\"key\":\"qmtimeonce\",\"value\":\"500\"},"
                                  "{\"key\":\"qmtimeday\",\"value\":\"5000\"},"
                                  "{\"key\":\"datime\",\"value\":\"1585024908941\"},"
                                  "{\"key\":\"astime\",\"value\":\"1677813054273\"},"
                                  "{\"key\":\"fenrun_1092\",\"value_list\":[{\"key\":\"app_sid\",\"value\":\"b9de3992\"}]}"
                                  "]}" % media_attribute_base64,
            "request_time":12345678
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        confdict = {
            "DYNC_component_mt": "1",
            "DYNC_calc_ad_cpm": "1",
            "DYNC_ad_cpm_layer_fix": "1",
            "DYNC_get_pic_size_from_feedbs_res": "1",
            "DYNC_set_as_product_type":"1",
            "DYNC_bes_target_tag_log": "1",  ##宏阳开关
            "DYNC_bes_media_info":"1",  ##使用media_name字段开关
            "DYNC_auto_media_update_feedas":"1",  ##本插件开关
            "DYNC_auto_media_feedas_rta": "1",  ##rta 本插件开关
            "DYNC_enable_novel_bid_layer":"1", ## 小说分层
            "DYNC_bes_gsp_update": "1", ## 虚拟底价开关
            "DYNC_novel_bid_layer_new": "1",
            "DYNC_proctect_ad_cpm_by_mincpm":"1",
            "DYNC_proctect_ad_cpm_by_mincpm_fix": "1",
            "DYNC_bes_proctect_ad_cpm":"1",
            "DYNC_bes_mingtou_adjust_ratio":"1",
            "DYNC_adjust_ad_cpm_cmatch_user_id":"1",
            "DYNC_simulation_pblog": "1",
            "DYNC_auto_media_update_feedas_v4": "1", ## 新开关-再营销-召回
            "DYNC_auto_media_update_feedas_v5": "1", ## 新开关-再营销-打点
            "DYNC_bes_remark_adcpm_update_v1": "1", ## 新开关-再营销-固定报价
            "DYNC_bes_remark_adcpm_update_v2": "1", ## 新开关-再营销-固定报价
            "DYNC_bes_remark_drop_monitor_url": "1", ## 新开关-再营销-去除als监控
            "DYNC_bes_remark_add_deeplink_url": "1", ## 新开关-再营销-增加deeplink_url
            "DYNC_parse_bes_boost_info": "1", ##解析as透传的bes_boost_info
            "DYNC_bes_boost_cpmdelta_fix": "1", ##解析as透传的bes_boost_info-修正delta_cpm
            "DYNC_bes_boost_support_update": "1", ##解析as透传的bes_boost_info-新增字段
            "DYNC_bes_bs_assistq_xbox": "1", ##解析as透传的bes_boost_info-新增字段
            "DYNC_bes_coldboot_cc_update": "1", ## 打开CC交互开关
            "DYNC_bes_boost_support_split": "1", ## 访问CC获取boost信息
            "DYNC_bes_boost_support": "1", ## 弱扶持-其他-boost
            "DYNC_bes_deviceid_pv_support_new": "1", ## 弱扶持-其他-刷次扶持
            "DYNC_add_bes_boost_log": "1",
            "DYNC_bes_support_v2": "1",
            "DYNC_bes_support_under_cpm": "1",
            "DYNC_bes_under_cpm_simu_log": "1",
            "DYNC_bes_coldboot_move":"1",
            "DYNC_bes_support_quit_total":"1",
            "DYNC_bes_support_quit_total_fix":"1",
            "DYNC_bes_support_tu_blacklist": "1", ## 扶持tu退场
            "DYNC_bes_support_order_change": "1", ## 调整扶持优先级
            "DYNC_bes_support_cpm_decay_new": "1", ## 过底价扶持cpm
            "DYNC_bes_support_v2": "1",
            "DYNC_bes_support_under_cpm": "1",
            "DYNC_bes_coldboot_ads_quit": "1",
            "DYNC_general_add_k_field": "1",
            "DYNC_bes_third_adx_calc_cpm_by_bid": "1",
            "DYNC_bes_third_adx_update_fix": "1",
            "DYNC_enable_competitor_info": "1",  ## 获取竞品信息
            "DYNC_enable_adx_media_attribute":"1",
            "DYNC_enable_media_attribute_log":"1",
            "DYNC_enable_parse_media_attribute":"1",
            "DYNC_enable_fix_parse_media_attribute":"1",
            "DYNC_enable_media_back_info":"1",
            "DYNC_enable_parse_qm_back_info":"1"
            }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.restart()
        self.t.tester.sendReq()

        # exp_str = "im_res_print media_back_info_log: qm_title[t], qm_price[1]"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "im_res_print media_back_info_log:" + \
        " qmtimeonce[500], qmtimeday[5000], astime[1677813054273], datime[1585024908941]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))