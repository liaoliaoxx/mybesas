#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@copyright: Baidu Inc
@date: 2023.10.31
"""
from lib.feedasmodule.feedas_import import *
import time

class TestBesIntalledBidratioAdjust(FeedAsCase):
    """
    TestBesIntalledBidratioAdjust
    """
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """公用配置等可在这里写"""

        confdict = {
            "DYNC_component_mt": "1",
            "DYNC_calc_ad_cpm": "1",
            "DYNC_fix_bda_diff": "1",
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
            "DYNC_add_getui_iad_ex": "1",
            "DYNC_enable_bes_rta_bs_module": 1,
            "DYNC_enable_geed": 1,
            "DYNC_fix_iad_ex": "1",
            "DYNC_add_iad_ex": "1",
            "DYNC_add_new_intent": "1",
            "DYNC_bes_remark_iad_ex": "1",
            "DYNC_bes_remark_feedproxy_post": "1",
            "DYNC_iad_ex_to_als_log": "1",
            "DYNC_add_bes_coldboot_asp":"1",
            "DYNC_bes_tag_to_ad": "1",
            "DYNC_bes_tag_to_ad_support": "1",
            "DYNC_bes_dev_enc_type_asp":"1",
            "DYNC_mt_mulit_size_info":"1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        # 基础流量配置
        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"beid","value":"111111" },' \
                             '{"key":"device_id", "value":"866111038940704" },' \
                             '{"key":"fc_mt_whitelist_new","value_list":[' \
                             '{"key":"mt_id_1", "value":"3177"},' \
                             '{"key":"mt_id_2", "value":"3177"}]},'\
                             '{"key":"fenrun_1288","value_list":[' \
                             '{"key":"wi","value":"1288_wi"},' \
                             '{"key":"fn","value":"1288_fn"},' \
                             '{"key":"ctk","value":"1288_ctk"},' \
                             '{"key":"tu","value":"1288_tu"},' \
                             '{"key":"tm","value":"1288_tm"},' \
                             '{"key":"acid","value":"1288_acid"},' \
                             '{"key":"sdk_v","value":"1288_sdkv"},' \
                             '{"key":"ssp","value":"1288_ssp"},' \
                             '{"key":"td","value":"1288_td"},' \
                             '{"key":"ch","value":"1288_ch"},' \
                             '{"key":"nttp","value":"1288_nttp"},' \
                             '{"key":"app_sid","value":"1288_appsid"}]},'\
                             '{"key":"iadex","value":"4338377200609987599,2450014305"}]}'
        confdict = {
            "search_id":1,
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":4,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "shown_info":"",
            "req_print":"wadptid:555555511118888; wuid:wiaui_1309841333_7833; \
                        wosid:1; wbwsver:IE_explorer; wosver:windows; \
                        wbwsid:800; wpt:2; cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 43)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].gid", 43)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].product_type", "5")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "src_id_conf[1].src_id", 1288)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare]."
                "plugin_desc[plugin_name=set_status_before_predictor].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=truncate]."
                "plugin_desc[plugin_name=default_show_control].alive", 1)
        self.t.feedas.ModifyConfByCfmod("global_params", "usercenter_srcids", "1288")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=43].stra_desc[name=smart_bid]."
                "plugin_desc[plugin_name=bes_ocpc_bid_ratio_support].alive", 1)


        ### 增加再营销字典
        automedia_miningtype_userid_dict = AutoMediaMiningtypeUseridDict()
        ###### 强扶持广告-cpm最大化筛选
        automedia_miningtype_userid_dict.append(**{"bes_target_tag": 22012,
            "tag_priority": 1,
            "tag_mining_type": 175,
            "user_id": "[\t11111111\t22222222\t]"})
        self.t.feedas.setReloadFile(AutoMediaMiningtypeUseridDict, automedia_miningtype_userid_dict)

        ##userid appbit词典
        bes_userid_appbit_dict = BesUseridAppbitDict()
        bes_userid_appbit_dict.append(**{"user_id": 1111, "app_bit":10})
        bes_userid_appbit_dict.append(**{"user_id": 2222, "app_bit":5})
        bes_userid_appbit_dict.append(**{"user_id": 3333, "app_bit":8})
        self.t.feedas.setReloadFile(BesUseridAppbitDict, bes_userid_appbit_dict)

        #userid调价词典
        bes_userid_install_bid_ratio_dict = BesUseridInstallBidRatioDict()
        bes_userid_install_bid_ratio_dict.append(**{"user_id": 1111, "cmatch":700, "install":1, "bid_ratio":1.3})
        bes_userid_install_bid_ratio_dict.append(**{"user_id": 2222, "cmatch":0, "install":0, "bid_ratio":1.2})
        bes_userid_install_bid_ratio_dict.append(**{"user_id": 3333, "cmatch":0, "install":1, "bid_ratio":0.8})
        self.t.feedas.setReloadFile(BesUseridInstallBidRatioDict, bes_userid_install_bid_ratio_dict)


    def test_1(self):
        """
        读安装状态
        """
        confdict = {\
                "DYNC_set_bes_app_install": "1",
                "DYNC_bes_userid_install_bidratio_adjust": "1",
                "DYNC_add_bes_app_install_to_kfield": "1",
                "DYNC_ocpc_feedback":"1",
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"idea_id": 1, "bid": 4200, "ad_type": 188, "user_id": 1111, "bid_type":3, "plan_id": 11, \
                   "unit_id": 11, "match_type": 20, "ocpc_level":2, "general_trans_info":
                       {"unit_add_time": "2020-07-10 10:01:01"}},
                  {"idea_id": 2, "bid": 4200, "ad_type": 188, "user_id": 2222, "bid_type":3, "plan_id": 22, \
                   "unit_id": 22, "match_type": 40, "ocpc_level":2, "general_trans_info":
                       {"unit_add_time": "2020-07-10 10:01:01"}},
                  {"idea_id": 3, "bid": 4000, "ad_type": 188, "user_id": 3333, "bid_type":3, "plan_id": 22, \
                   "unit_id": 22, "match_type": 40, "ocpc_level":2, "general_trans_info":
                       {"unit_add_time": "2020-07-10 10:01:01"}}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "td.aspreq_data.iad_ex_list[0]:[4338377200609987599]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "td.aspreq_data.iad_ex_list[1]:[2450014305]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


        ### smartbid 设置bidratio
        exp_str = "[bes_ocpc_bid_ratio_support] adv[1111] app_install[1] "\
                "cmatch[700] adjust ocpc_bid_ratio[1.690] "\
                "with bes_app_install_bid_ratio[1.300]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[bes_ocpc_bid_ratio_support] adv[2222] app_install[0] "\
                "all cmatch adjust ocpc_bid_ratio[1.560] "\
                "with bes_app_install_bid_ratio[1.200]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[bes_ocpc_bid_ratio_support] adv[3333] app_install[0] "\
                "not found in bes_userid_install_bid_ratio_dict"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
