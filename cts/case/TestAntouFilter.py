#!/usr/bin/env python
# -*- coding: utf-8 -*-
"""
@author:zhaotao03
@copyright: Baidu Inc
@date: 2023.07
"""
from lib.feedasmodule.feedas_import import *
import time

class TestAntouFilter(FeedAsCase):
    """
    Antou entity userid filter
    """
    OWNER = "zhaotao03"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """公用配置等"""

        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"fc_mt_whitelist_new","value_list":[' \
                '{"key":"mt_id_1", "value":"3177"},' \
                '{"key":"mt_id_2", "value":"3177"}]},'\
                '{"key":"refresh_count","value":"5"},' \
                '{"key":"app_sid", "value":"test_appsid"},' \
                '{"key":"tu", "value":"test_tu"}, {"key": "fenrun_1301", "value_list":[' \
                    '{"key":"wi","value":"1301_wi"},' \
                    '{"key":"fn","value":"1301_fn"},' \
                    '{"key":"ctk","value":"1301_ctk"},' \
                    '{"key":"tu","value":"1301_tu_id"},' \
                    '{"key":"adclass", "value":"1301_adclass"},' \
                    '{"key":"tm","value":"1301_tm"},' \
                    '{"key":"acid","value":"1301_acid"},' \
                    '{"key":"sdk_v","value":"1301_sdkv"},' \
                    '{"key":"ssp","value":"1301_ssp"},' \
                    '{"key":"td","value":"1301_td"},' \
                    '{"key":"ch","value":"1301_ch"},' \
                    '{"key":"nttp","value":"1301_nttp"},' \
                    '{"key":"app_sid","value":"1301_appsid"}]}]}'
        confdict = {
            "search_id":1,
            "src_num":1,
            "src_id_0":1301,
            "req_num_0":1,
            "passport":987654321,
            "refer":"https://real.refer",
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "bes_device_id_list":
                '[{"id":"-", "type":1, "crypto":1, "source":1, "ori_type":2}]', # device_id
            "general_trans_data":general_trans_data,
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                    "wnettype:2;ua:hewu_ua_11;" \
                    "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                    "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.setGflag("bda_test")
        confdict = {
            "DYNC_component_mt":"1",
            "DYNC_enable_novel_bid_layer":"1",
            "DYNC_calc_ad_cpm": "1",
            "DYNC_ad_cpm_layer_fix": "1",
            "DYNC_novel_bid_layer_new": "1",
            "DYNC_get_pic_size_from_feedbs_res":"1",
            "DYNC_feedbes_roiq": "1",
            "DYNC_is_set_ad_cpm_ratio_notice":"1",
            "DYNC_proctect_ad_cpm_by_mincpm":"1",
            "DYNC_proctect_ad_cpm_by_mincpm_fix": "1",
            "DYNC_bes_proctect_ad_cpm":"1",
            "DYNC_bes_mingtou_adjust_ratio":"1",
            "DYNC_adjust_ad_cpm_cmatch_user_id":"1",
            "DYNC_bes_third_adx_adcpm_ratio":"1",
            "DYNC_bes_third_adx_calc_cpm_by_bid":"1",
            "DYNC_simulation_pblog": "1",
            "DYNC_bes_under_cpm_simu_log": "1",
            "DYNC_deviceid_null_filter_simu_log":"1",
            "DYNC_enable_bes_device_id_info": 1,
            "DYNC_enable_device_id_ori_type": 1,
            }
        self.t.feedas.setConfsValue("switches", **confdict)

        confdict = {
                "DYNC_adv_add_ori_bid": "1",
                "DYNC_add_bes_field":"1",
                "DYNC_bes_media_info":"1",
                "DYNC_enable_feedbesroihq": "1",
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("feedbes_roiq")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 44)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1301].gid", 44)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1301].product_type", 5)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "src_id_conf[1].src_id", 1301)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=44].stra_desc[name=price]." \
                "plugin_desc[plugin_name=calc_vcg_price].alive", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
                 "gid_conf[gid=44].stra_desc[name=data_prepare]" \
                 ".plugin_desc[plugin_name=set_status].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "src_id_conf[src_id=1301].stra_desc[name=price]." \
                "plugin_desc[plugin_name=calc_gsp_bes].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "src_id_conf[src_id=1301].stra_desc[name=price]." \
                "plugin_desc[plugin_name=calc_gsp_bes].plugin_params.is_use_cpm_thr_price", "1")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
                "src_id_conf[src_id=1301].stra_desc[name=truncate]" \
                ".plugin_desc[plugin_name=default_show_control].alive", 1)

        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":1, "ctrq":200000})
        idea_ctrq_dict.append(**{"idea_id":2, "ctrq":200000})
        idea_ctrq_dict.append(**{"idea_id":3, "ctrq":200000})
        self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)

        feedbsdata = FeedAsFeedProxyStubData()
        update = [\
                {"user_id":1, "unit_id": 11, "idea_id": 1, "ad_lib_src": 4, "bid":300,
                    "bid_type":3, "trans_type":4, "entity_id":1},
                {"user_id":2, "unit_id": 22, "idea_id": 2, "ad_lib_src": 2, "bid":600,
                    "bid_type":3, "trans_type":4, "entity_id":2},
                {"user_id":3, "unit_id": 33, "idea_id": 3, "ad_lib_src": 2, "bid":500,
                    "bid_type":3, "trans_type":4, "entity_id":3},
                {"user_id":4, "unit_id": 44, "idea_id": 4, "ad_lib_src": 4, "bid":40,
                    "bid_type":1, "trans_type":4, "entity_id":4}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

    def test_antou_entity_userid(self):
        """
        antou_entity_userid
        """

        confdict = {
            "DYNC_get_enetity_id_from_proxy":"1",
            "DYNC_add_content_center_interest":"1",
            "DYNC_enable_entityid_asp":"1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=44].stra_desc[name=admit]." \
            "plugin_desc[plugin_name=antou_entity_userid_filter_admit].alive", 1)

        ### 暗投主体屏蔽名单
        antou_entity_filter_dict = AntouEntityFilterDict()
        antou_entity_filter_dict.append(**{"entity_id_new":2})
        self.t.feedas.setReloadFile(AntouEntityFilterDict, antou_entity_filter_dict)

        ### 暗投账户屏蔽名单
        antou_userid_filter_dict = AntouUseridFilterDict()
        antou_userid_filter_dict.append(**{"user_id":3})
        self.t.feedas.setReloadFile(AntouUseridFilterDict, antou_userid_filter_dict)

        ### 发送请求
        self.t.feedas.restart()
        self.t.tester.sendReq()

        ### 主体屏蔽
        exp_str = "Entity[2] hit the AntouEntityFilterDict and ftype[2] is filtered"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        ### 账户屏蔽
        exp_str = "Userid[3] hit the AntouUseridFilterDict and ftype[2] is filtered"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "adv[1] log entity_id_new to asp feed_ad_interest_tag[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_antou_media_adv_filter(self):
        """
        antou_media_adv_filtertest_antou_media_adv_filter
        """

        confdict = {
            "DYNC_get_enetity_id_from_proxy":"1",
            "DYNC_add_content_center_interest":"1",
            "DYNC_enable_entityid_asp":"1",
            "DYNC_enable_antou_media_adv_filter":"1",
            "DYNC_enable_adcpm_divid_info_als":"1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=44].stra_desc[name=admit]." \
            "plugin_desc[plugin_name=antou_entity_userid_filter_admit].alive", 1)
        
        ### 暗投主体屏蔽名单
        antou_entity_filter_dict = AntouEntityFilterDict()
        antou_entity_filter_dict.append(**{"entity_id_new":2})
        self.t.feedas.setReloadFile(AntouEntityFilterDict, antou_entity_filter_dict)

        ### 暗投账户屏蔽名单
        antou_userid_filter_dict = AntouUseridFilterDict()
        antou_userid_filter_dict.append(**{"user_id":3})
        self.t.feedas.setReloadFile(AntouUseridFilterDict, antou_userid_filter_dict)

        ### 暗投trans_type屏蔽
        antou_media_adv_filter_dict = AntouMediaAdvFilterDict()
        antou_media_adv_filter_dict.append(**{"media_adv_dim": 1, "media_key": "713", "ftype": 4, "adv_key": 4})
        self.t.feedas.setReloadFile(AntouMediaAdvFilterDict, antou_media_adv_filter_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        ### trans_type屏蔽
        exp_str = "cmatch[713], app_sid[1301_appsid], ftype[4], trans_type[4], entity_id[1],"\
                " user_id[1] is filtered"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        ### 未屏蔽
        exp_str = "cmatch[713], app_sid[1301_appsid], ftype[2], trans_type[4], entity_id[3],"\
                " user_id[3] not hit AntouMediaAdvFilterDict"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        ### 未屏蔽
        exp_str = "cmatch[713], app_sid[1301_appsid], ftype[2], trans_type[4], entity_id[3],"\
                " user_id[3] not hit AntouMediaAdvFilterDict"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        ### trans_type屏蔽
        exp_str = "cmatch[713], app_sid[1301_appsid], ftype[4], trans_type[4], entity_id[4],"\
                " user_id[4] is filtered"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


        ### 落点测试
        exp_str = "print_adcpm_divid_info: [DqnBegin__DqnEnd]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


