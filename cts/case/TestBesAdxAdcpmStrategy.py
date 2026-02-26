#!/usr/bin/env python
# -*- coding: utf-8 -*-
"""
@author: zhaotao03
@copyright: Baidu Inc
@date: 2023
"""
from lib.feedasmodule.feedas_import import *

class TestBesAdxAdcpmStrategy(FeedAsCase):
    """
    TestBesAdxAdcpmStrategy
    """
    OWNER = "zhaotao03"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """公用配置等可在这里写"""
        self.t.feedas.setGflag("bda_test")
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
                             '{"key":"app_sid","value":"1288_appsid"}]}]}'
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
        self.t.feedas.ModifyConfByCfmod("show_control_exp", \
                                        "show_src_exp_conf[src_id=1288].exper[exper_id=0].truncate_num", 6)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare]."\
                "plugin_desc[plugin_name=set_bes_adv_support_status].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare]."\
                "plugin_desc[plugin_name=set_status_before_predictor].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare]."\
                "plugin_desc[plugin_name=set_status].alive", 1)

        # 获取兴趣 兴趣门槛
        confdict = {
                "DYNC_set_bda_nodiaff_dtime": "1",
                "DYNC_use_goldengate_interest": "1",
                "DYNC_enable_filter_interest_source": "0",
                "DYNC_enable_print_new_interests_num": "1"
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("global_params", "interest_id_max_num", "6")

        ### roiq配置
        confdict = {
                "DYNC_adv_add_ori_bid": "1",
                "DYNC_add_bes_field":"1",
                "DYNC_bes_media_info":"1",
                "DYNC_enable_feedbesroihq": "1",
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("feedbes_roiq")

        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase]."
                "models[model_name=feedbesroiq].enabled", 1)
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare].plugin_desc[plugin_name=" \
                "set_status_new].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare].plugin_desc[plugin_name=" \
                "ocpx_process_post_predictor].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare].plugin_desc[plugin_name=" \
                "interact_with_predictor].alive", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare].plugin_desc[plugin_name=" \
                "send_predictor_async].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare].plugin_desc[plugin_name=" \
                "recv_predictor_async_new].alive", 1)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=smart_bid]."\
                "plugin_desc[plugin_name=ocpc_bid].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=smart_bid]."\
                "plugin_desc[plugin_name=ocpc_bid]."\
                "plugin_params.ocpc_bid_ratio", 1.0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=smart_bid]."\
                "plugin_desc[plugin_name=ocpc_bid]."\
                "plugin_params.calibration_ratio", 1.0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=smart_bid]."\
                "plugin_desc[plugin_name=ocpc_bid]."\
                "plugin_params.ann_ocpc_bid_ratio", 1.0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=smart_bid]."\
                "plugin_desc[plugin_name=ocpc_bid]."\
                "plugin_params.enable_ocpc_virtual_mt_smart_bid", 0)

        # transfer_ratio打平线上配置
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]."\
                "plugin_desc[plugin_name=transfer_ratio].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]."\
                "plugin_desc[plugin_name=transfer_ratio].plugin_params.cpm_ue_thresh", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]."\
                "plugin_desc[plugin_name=transfer_ratio].plugin_params.transfer_ratio", 1.0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]."\
                "plugin_desc[plugin_name=transfer_ratio].plugin_params.wctr", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]."\
                "plugin_desc[plugin_name=transfer_ratio].plugin_params.multarget_ctr_ctrq_sort_t", 1.0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]."\
                "plugin_desc[plugin_name=transfer_ratio].plugin_params.multarget_clkq_ctrq_sort_t", 1.0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]."\
                "plugin_desc[plugin_name=transfer_ratio].plugin_params.wclkq", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]."\
                "plugin_desc[plugin_name=transfer_ratio].plugin_params.clkq_sort_t", 1.0)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]." \
                "plugin_desc[plugin_name=set_bes_strong_support].alive", 1)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]." \
                "plugin_desc[plugin_name=bes_boost_exit].alive", 1)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]." \
                "plugin_desc[plugin_name=bes_coldboot_adv_quit].alive", 1)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]." \
                "plugin_desc[plugin_name=bes_boost_set_status].alive", 1)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]." \
                "plugin_desc[plugin_name=set_bes_cpm_support].alive", 1)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=smart_bid]." \
                "plugin_desc[plugin_name=bes_boost_transfer].alive", 1)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=filter]." \
                "plugin_desc[plugin_name=thr_filter].alive", 1)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=filter]." \
                "plugin_desc[plugin_name=deeproiq_filter].alive", 1)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]." \
                "plugin_desc[plugin_name=calc_vcg_price].alive", 0)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]." \
                "plugin_desc[plugin_name=calc_gsp_bes].alive", 1)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                 "gid_conf[gid=43].stra_desc[name=price]." \
                "plugin_desc[plugin_name=bes_before_support_quit].alive", 1)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                 "gid_conf[gid=43].stra_desc[name=price]." \
                "plugin_desc[plugin_name=bes_mvp_budget].alive", 1)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]." \
                "plugin_desc[plugin_name=bes_all_support].alive", 1)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=adv_position_change_retro]."\
                "plugin_desc[plugin_name=process_position].alive", 0)

        ### src_id策略
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
                "src_id_conf[src_id=1288].stra_desc[name=prepare]" \
                ".plugin_desc[plugin_name=transfer_ratio].alive", 0)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "src_id_conf[src_id=1288].stra_desc[name=price]." \
                "plugin_desc[plugin_name=calc_vcg_price].alive", 0)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "src_id_conf[src_id=1288].stra_desc[name=price]." \
                "plugin_desc[plugin_name=calc_mincpm_price].alive", 0)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
                "src_id_conf[src_id=1288].stra_desc[name=truncate]." \
                "plugin_desc[plugin_name=default_show_control].alive", 1)

         # 报价系数字典
        bes_adjust_ratio_dict = BesAdjustRatioSupportDict()
        bes_adjust_ratio_dict.append(**{"cmatch": 700, "key_1":0, "key_2":"1288_tu", "ad_lib_src":65535,
            "ad_cpm_ratio": 0.6, "adv_sort_ratio": 1.0, "adv_price_ratio": 0.8})
        self.t.feedas.setReloadFile(BesAdjustRatioSupportDict, bes_adjust_ratio_dict)

    def test_1(self):
        """
        DYNC_adx_ocpc_idx_v2:1
        """
        ### 开关
        confdict = {\
                "DYNC_enable_bes_mvp_budget": "1",
                "DYNC_enable_bes_adx_strategy_control": "1",
                "DYNC_bes_adx_strategy_control_v3": "1",
                "DYNC_adx_ocpc_idx_v2": "1",
                "DYNC_enable_print_crowd_bid_info_to_asplog": "1"
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("feedbes_roiq")

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]."\
                "plugin_desc[plugin_name=bes_adcpm_set_status].alive", 1)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                 "gid_conf[gid=43].stra_desc[name=price]." \
                "plugin_desc[plugin_name=bes_adcpm_strategy_all].alive", 1)

        # 分桶词表
        bes_adx_adcpm_strategy_dict = BesAdxAdcpmStrategyDict()
        bes_adx_adcpm_strategy_dict.append(**{"app_sid":"1288_appsid", "tu":"1288_tu", "userid":1111, "event_hour":7, \
                "mining_type":11, "flow_type":1, "target_ratio":0.6, "min_ratio":0.2, "max_ratio":4.0, \
                "bes_adx_adcpm_bucket":"[\t1000\t2000\t1000\t1000\t100\t0.5\t2000\t3000\t1000\t100000\t300000\t0.8\t]"})
        bes_adx_adcpm_strategy_dict.append(**{"app_sid":"1288_appsid", "tu":"1288_tu", "userid":2222, "event_hour":25, \
                "mining_type":22, "flow_type":1, "target_ratio":0.6, "min_ratio":0.2, "max_ratio":4.0, \
                "bes_adx_adcpm_bucket": "[\t0\t1000\t400\t100000\t100000\t0.5\t]"})
        bes_adx_adcpm_strategy_dict.append(**{"app_sid":"1288_appsid", "tu":"1288_tu", "userid":3333, "event_hour":25, \
                "mining_type":-1, "flow_type":1, "target_ratio":0.6, "min_ratio":0.2, "max_ratio":4.0, \
                "bes_adx_adcpm_bucket": "[\t0\t1000\t500\t100000\t100000\t0.5\t2000\t3000\t1000\t10000\t1000\t0.5\t]"})
        self.t.feedas.setReloadFile(BesAdxAdcpmStrategyDict, bes_adx_adcpm_strategy_dict)


        ### 广告
        ###### 广告桩
        feedbsdata = FeedAsFeedProxyStubData()
        update = [\
            ### ocpc广告
            {"idea_id":111, "bid":2, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":1111, "plan_id": 111, "unit_id": 111,
                "winfo_id": 111, "match_type": 14, "mining_type": 11,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{}},
            ### ocpc广告
            {"idea_id":211, "bid":2, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":2222, "plan_id": 211, "unit_id": 211,
                "winfo_id": 211, "match_type": 14, "mining_type":22,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{}},
            ### ocpc广告
            {"idea_id":311, "bid":2, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":3333, "plan_id": 311, "unit_id": 311,
                "winfo_id": 311, "match_type": 15, "mining_type":44,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{}}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        #### ctrq
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":111, "ctrq":100000})
        idea_ctrq_dict.append(**{"idea_id":211, "ctrq":100000})
        idea_ctrq_dict.append(**{"idea_id":311, "ctrq":100000})

        #### roiq
        results = [\
                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.03, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.02, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.02, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setFeedBesRoiqData(results)

        ### 发送请求
        self.t.feedas.restart()
        self.t.tester.sendReq()

        #### 广告1111
        exp_str = "hit bes_adx_adcpm_strategy_dict: app_sid[1288_appsid], tu[1288_tu], user_id[1111], event_hour[7], " \
                "mining_type[11], _adx_adcpm_bucket_list_size[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "bes_adx_adcpm_strategy_dict find bucket, userid[1111], adcpm[1800000], left_adcpm[1000000], "\
                "right_adcpm[2000000], cur_sprice[1000000], cur_ctr_buc[1000], cur_cvr_buc[100], cur_win_ratio[0.50]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # 调整生效
        exp_str= "bes_adx_strategy_control_v3 adjust adcpm[1800000] final to optimal_adcpm[2500000], ad_cpm_ratio[0.83]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # simu打点
        exp_str = "simu_log->adv[111], adx_adcpm_info[1_1288_appsid_1288_tu_1111_7_11_1_30_1500_1800000_1000000_1000_"\
                "100_0.50_1500000.00_500000.00_75.00_0.00_1_2500000_100000_300000_0.80_2400000.00_800000.00_"\
                "36000000.00_105600000.00_1.39]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # asp打点
        exp_str = "print_crowd_bid_info_to_asplog: 1_1288_appsid_1288_tu_1111_7_11_1_30_1500_1800000_1000000_1000_100_"\
                "0.50_1500000.00_500000.00_75.00_0.00_1_2500000_100000_300000_0.80_2400000.00_800000.00_36000000.00_"\
                "105600000.00_1.39"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        #### 广告2222
        exp_str = "hit bes_adx_adcpm_strategy_dict: app_sid[1288_appsid], tu[1288_tu], user_id[2222], event_hour[7], " \
                "mining_type[22], _adx_adcpm_bucket_list_size[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # simu打点
        exp_str = "simu_log->adv[211], adx_adcpm_info[1_1288_appsid_1288_tu_2222_7_22]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # asp打点
        exp_str = "print_crowd_bid_info_to_asplog: 1_1288_appsid_1288_tu_2222_7_22"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        #### 广告3333
        exp_str = "hit bes_adx_adcpm_strategy_dict: app_sid[1288_appsid], tu[1288_tu], user_id[3333], event_hour[7], " \
                "mining_type[44], _adx_adcpm_bucket_list_size[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_2(self):
        """
        DYNC_adx_ocpc_idx_v2:0
        """
        ### 开关
        confdict = {\
                "DYNC_enable_bes_mvp_budget": "1",
                "DYNC_enable_bes_adx_strategy_control": "1",
                "DYNC_bes_adx_strategy_control_v3": "1",
                "DYNC_enable_print_crowd_bid_info_to_asplog": "1"
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("feedbes_roiq")

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]."\
                "plugin_desc[plugin_name=bes_adcpm_set_status].alive", 1)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                 "gid_conf[gid=43].stra_desc[name=price]." \
                "plugin_desc[plugin_name=bes_adcpm_strategy_all].alive", 1)

        # 分桶词表
        bes_adx_adcpm_strategy_dict = BesAdxAdcpmStrategyDict()
        bes_adx_adcpm_strategy_dict.append(**{"app_sid":"1288_appsid", "tu":"1288_tu", "userid":1111, "event_hour":7, \
                "mining_type":11, "flow_type":1, "target_ratio":0.6, "min_ratio":0.2, "max_ratio":4.0, \
                "bes_adx_adcpm_bucket":"[\t1000\t2000\t1000\t1000\t100\t0.5\t2000\t3000\t1000\t100000\t300000\t0.8\t]"})
        bes_adx_adcpm_strategy_dict.append(**{"app_sid":"1288_appsid", "tu":"1288_tu", "userid":2222, "event_hour":25, \
                "mining_type":22, "flow_type":1, "target_ratio":0.6, "min_ratio":0.2, "max_ratio":4.0, \
                "bes_adx_adcpm_bucket": "[\t0\t1000\t400\t100000\t100000\t0.5\t]"})
        bes_adx_adcpm_strategy_dict.append(**{"app_sid":"1288_appsid", "tu":"1288_tu", "userid":3333, "event_hour":7, \
                "mining_type":33, "flow_type":1, "target_ratio":0.6, "min_ratio":0.2, "max_ratio":4.0, \
                "bes_adx_adcpm_bucket": "[\t0\t1000\t500\t100000\t100000\t0.5\t2000\t3000\t1000\t10000\t1000\t0.5\t]"})
        self.t.feedas.setReloadFile(BesAdxAdcpmStrategyDict, bes_adx_adcpm_strategy_dict)


        ### 广告
        ###### 广告桩
        feedbsdata = FeedAsFeedProxyStubData()
        update = [\
            ### ocpc广告
            {"idea_id":111, "bid":2, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":1111, "plan_id": 111, "unit_id": 111,
                "winfo_id": 111, "match_type": 14, "mining_type": 11,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{}},
            ### ocpc广告
            {"idea_id":211, "bid":2, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":2222, "plan_id": 211, "unit_id": 211,
                "winfo_id": 211, "match_type": 14, "mining_type":22,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{}},
            ### ocpc广告
            {"idea_id":311, "bid":2, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":3333, "plan_id": 311, "unit_id": 311,
                "winfo_id": 311, "match_type": 15, "mining_type":33,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{}}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        #### ctrq
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":111, "ctrq":100000})
        idea_ctrq_dict.append(**{"idea_id":211, "ctrq":100000})
        idea_ctrq_dict.append(**{"idea_id":311, "ctrq":100000})

        #### roiq
        results = [\
                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.03, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.02, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.02, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setFeedBesRoiqData(results)

        ### 发送请求
        self.t.feedas.restart()
        self.t.tester.sendReq()

        #### 广告1111
        exp_str = "hit bes_adx_adcpm_strategy_dict: app_sid[1288_appsid], tu[1288_tu], user_id[1111], event_hour[7], " \
                "mining_type[11], _adx_adcpm_bucket_list_size[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # 调整生效
        exp_str= "bes_adx_strategy_control_v3 adjust adcpm[1800000] final to optimal_adcpm[2500000], ad_cpm_ratio[0.83]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # simu打点
        exp_str = "simu_log->adv[111], adx_adcpm_info[1_1288_appsid_1288_tu_1111_7_11_1_30_1500_1800000_1000000_1000_"\
                "100_0.50_1500000.00_500000.00_75.00_-499925.00_1_2500000_100000_300000_0.80_2400000.00_800000.00_"\
                "36000000.00_35200000.00_1.39]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # asp打点
        exp_str = "print_crowd_bid_info_to_asplog: 1_1288_appsid_1288_tu_1111_7_11_1_30_1500_1800000_1000000_1000_"\
                "100_0.50_1500000.00_500000.00_75.00_-499925.00_1_2500000_100000_300000_0.80_2400000.00_800000.00_"\
                "36000000.00_35200000.00_1.39"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        #### 广告2222
        exp_str = "hit bes_adx_adcpm_strategy_dict: app_sid[1288_appsid], tu[1288_tu], user_id[2222], event_hour[7], " \
                "mining_type[22], _adx_adcpm_bucket_list_size[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # simu打点
        exp_str = "simu_log->adv[211], adx_adcpm_info[1_1288_appsid_1288_tu_2222_7_22]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # asp打点
        exp_str = "print_crowd_bid_info_to_asplog: 1_1288_appsid_1288_tu_2222_7_22"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
