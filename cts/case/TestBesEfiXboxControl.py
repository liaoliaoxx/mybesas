#!/usr/bin/env python
# -*- coding: utf-8 -*-
"""
@author: yuheng02
@copyright: Baidu Inc
@date: 20240424
"""
from lib.feedasmodule.feedas_import import *
import time

class TestBesEfiXboxControl(FeedAsCase):
    """
    TestBesEfiXboxControl
    """

    OWNER = "yuheng02"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []
    day_of_year = time.strftime("%Y-%m-%d", time.localtime())

    def setUp(self):
        """公用配置等可在这里写"""
        redisdata = FeedAsRedisStubData(self.mp.m.env_num)
        self.day_of_year = time.strftime("%Y-%m-%d", time.localtime())
        pv_key = "idfa_test_123" + "_" + str(self.day_of_year)
        print pv_key
        redisdata.setIncrData(pv_key)

        self.t.feedas.setGflag("bda_test")
        self.t.feedas.setGflag("new_nl_platform")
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
            "DYNC_enable_parse_competition_info":"1",
            "DYNC_enable_compet_info_asp_log":"1",
            "DYNC_notice_add_tu_appsid_fix": "1",
            "DYNC_asp_bes_level":1,
            "DYNC_adjust_ratio_mingtou_dangxuan":"0",
            "DYNC_bes_mingtou_adjust_ratio":"1",
            "DYNC_enable_bes_ctrq_adjust":"1",
            "DYNC_feedproxy_switch": "1",
            "DYNC_stra_arch_merge_dnnbesq": "1",
            "DYNC_enable_redis_cluster": "1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        # 基础流量
        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"device_id","value":"idfa_test_123"},' \
                '{"key":"refresh_count","value":"5"},' \
                '{"key":"app_sid", "value":"test_appsid"},' \
                '{"key":"tu", "value":"test_tu"}, {"key": "fenrun_1288", "value_list":[' \
                    '{"key":"wi","value":"1288_wi"},' \
                    '{"key":"fn","value":"1288_fn"},' \
                    '{"key":"ctk","value":"1288_ctk"},' \
                    '{"key":"tu","value":"1288_tu"},' \
                    '{"key":"adclass", "value":"1288_adclass"},' \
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
            "refer":"https://xianzhao.refer",
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                    "wnettype:2;ua:hewu_ua_11;" \
                    "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                    "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.setGflag("enable_redis_cluster", "yes")
        self.t.feedas.ModifyConfByCfmod("global_params", "redis_cluster_process_expect_run_time", 2)
        self.t.feedas.InsertConfByCfmod("modules", "[phase[4].@module]")
        self.t.feedas.InsertConfByCfmod("modules", "phase[4].module[-1].identifier", "RedisClusterProcessModule")

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[" + \
            "plugin_name=interact_with_predictor].alive", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_status_new].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=send_predictor_async].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=recv_predictor_async_new].alive", 1)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].product_type", "5")
        self.t.feedas.ModifyConfByCfmod("bes_level_strategy",
            "bes_level_stra_desc[strategy_tag=2].ignore_downstream_params.ignore_feeddnnbesq", 0)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
            "new_predict_phases[phase_name=unified_predict_phase].models[model_name=feeddnnbesq].enabled", 1)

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
                "gid_conf[gid=43].stra_desc[name=data_prepare]."\
                "plugin_desc[plugin_name=set_status_new].plugin_params.minbid", 10)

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
                "plugin_desc[plugin_name=set_ocpc_to_ocpm_mul_src].alive", 1)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]." \
                "plugin_desc[plugin_name=bes_boost_set_status_new].alive", 1)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]." \
                "plugin_desc[plugin_name=bes_boost_exit].alive", 1)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]." \
                "plugin_desc[plugin_name=bes_boost_cpm_support].alive", 1)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=smart_bid]." \
                "plugin_desc[plugin_name=bes_boost_transfer].alive", 1)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=smart_bid]." \
                "plugin_desc[plugin_name=bes_boost_bid_support].alive", 1)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=filter]." \
                "plugin_desc[plugin_name=thr_filter].alive", 1)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=filter]." \
                "plugin_desc[plugin_name=deeproiq_filter].alive", 1)

        ###
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]." \
                "plugin_desc[plugin_name=calc_vcg_price].alive", 0)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]." \
                "plugin_desc[plugin_name=calc_gsp_bes].alive", 1)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]." \
                "plugin_desc[plugin_name=calc_gfp_bes].alive", 1)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]." \
                "plugin_desc[plugin_name=bes_mvp_cost_money].alive", 1)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]." \
                "plugin_desc[plugin_name=bes_mvp_save_money].alive", 1)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]." \
                "plugin_desc[plugin_name=bes_all_support].alive", 1)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_price_limits].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=calc_mincpm_price].alive", 0)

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

        self.t.feedas.ModifyConfByCfmod("global_params", "usercenter_srcids", "1288")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_coldboot_minbid", "2")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_coldboot_mincpm", "1.0")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_coldboot_quit_conv_thr", "20")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_support_type_need_tu_quit", "63")

        ### customer_center
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare]"\
                ".plugin_desc[plugin_name=send_customercenter_async].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare]"\
                ".plugin_desc[plugin_name=recv_customercenter_async].alive", 1)

        ### 助攻q相关配置
        self.t.feedas.ModifyConfByCfmod("global_params", "assistq_num", "3")


        # 报价系数字典
        bes_adjust_ratio_dict = BesAdjustRatioSupportDict()
        bes_adjust_ratio_dict.append(**{"cmatch": 700, "key_1":0, "key_2":"1288_tu", "ad_lib_src":65535,
            "ad_cpm_ratio": 0.6, "adv_sort_ratio": 1.0, "adv_price_ratio": 0.8})
        self.t.feedas.setReloadFile(BesAdjustRatioSupportDict, bes_adjust_ratio_dict)

        assistq_partition_dict = AssistQPartitionDict()
        assistq_partition_dict.append(**{"assistq_type": "0", "model_id": "123", "partition": "0", "is_used": "1"})
        self.t.feedas.setReloadFile(AssistQPartitionDict, assistq_partition_dict)

        ### boost->g_switchs
        confdict = {
                "DYNC_enable_bes_support_modify": "1",
                "DYNC_bes_boost_change_cc": "1",
                "DYNC_bes_boost_explore_roiq_thr": "1",
                "DYNC_bes_boost_explore_switch": "1",
                "DYNC_bes_boost_explore_switch_2": "1",
                "DYNC_bes_boost_explore_switch_2_fix": "1",
                "DYNC_bes_boost_explore_switch_2_nobudget": "1",
                "DYNC_bes_backfill_flag_update": "1",
                "DYNC_bes_mvp_update": "1",
                "DYNC_bes_mvp_update_v5": "1",
                "DYNC_bes_mvp_update_v5_v1": "1",
                "DYNC_bes_mvp_update_v5_v2": "1",
                "DYNC_bes_mvp_update_v6": "1",
                "DYNC_bes_boost_tu_blacklist": "1",
                "DYNC_bes_boost_strong_move": "1",
                "DYNC_bes_boost_coldboot_move": "1",
                "DYNC_bes_boost_trade_move": "1",
                "DYNC_bes_boost_device_pv_move": "1",
                "DYNC_bes_boost_assitq_move": "1",
                "DYNC_bes_mvp_backfill_move": "1",
                "DYNC_bes_mvp_filled_move": "1",
                "DYNC_bes_mvp_update_v7": "1",
                "DYNC_bes_mvp_update_v8": "1",
                "DYNC_bes_mvp_update_v9": "1",
                "DYNC_bes_mvp_update_cpc_fix": "1",
                "DYNC_bes_change_gfp": "1",
                "DYNC_add_user_xbox_center": "1",
                "DYNC_add_adplus_trans_info": "1",
                "DYNC_enable_bes_device_id_info": "1",
                "DYNC_enable_device_id_ori_type": "1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        ### boost->global_params
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_support_need_customercenter", "8")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_strong_support_remark_mining_type_list", "77")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_pv_limit", "5")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_remark_adcpm_ratio", 10.0)
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_boost_type_bit_list", "0,2,3,4,6,8")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_support_pass_thr_filter", 255)
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_support_pass_deeproiq_filter", 255)
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_support_pass_dup_filter", 255)

    def testBesEfiTuNotAllow(self):
        """
        testBesEfiTuNotAllow
        """

        # 基础流量配置
        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"device_id","value":"idfa_test_123"},' \
                '{"key":"refresh_count","value":"5"},' \
                '{"key":"app_sid", "value":"test_appsid"},' \
                '{"key":"A", "value":"3"},' \
                '{"key":"B", "value":"2000.123"},' \
                '{"key":"C", "value":"3"},' \
                '{"key":"S", "value":"0"},' \
                '{"key":"tu", "value":"test_tu"}, {"key": "fenrun_1288", "value_list":[' \
                '{"key":"wi","value":"1288_wi"},' \
                    '{"key":"fn","value":"1288_fn"},' \
                    '{"key":"ctk","value":"1288_ctk"},' \
                    '{"key":"tu","value":"1288_tu"},' \
                    '{"key":"adclass", "value":"1288_adclass"},' \
                    '{"key":"tm","value":"1288_tm"},' \
                    '{"key":"acid","value":"1288_acid"},' \
                    '{"key":"sdk_v","value":"1288_sdkv"},' \
                    '{"key":"ssp","value":"1288_ssp"},' \
                    '{"key":"td","value":"1288_td"},' \
                    '{"key":"ch","value":"1288_ch"},' \
                    '{"key":"nttp","value":"1288_nttp"},' \
                    '{"key":"app_sid","value":"1288_appsid"}]}]}'
        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":4,
            "passport":987654321,
            "refer":"https://xianzhao.refer",
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                    "wnettype:2;ua:hewu_ua_11;" \
                    "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                    "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        confdict = {
            "DYNC_bes_mvp_top_support_simu_log":"1",
            "DYNC_enable_redis_cluster":"1",
            "DYNC_enable_bes_deviceid_pv_group":"1",
            "DYNC_ocpc_click_bid":"1",
            "DYNC_bes_compet_boost": "1",
            "DYNC_bes_compet_boost_v2": "1",
            "DYNC_bes_compet_boost_abcs": "1",
            "DYNC_bes_compet_boost_biaoji": "1",
            "DYNC_bes_compet_boost_shuaci": "1",
            "DYNC_bes_shows_efi_deviceid_limit": "1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=dedup]." \
                "plugin_desc[plugin_name=dedup_proc].alive", 0)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]." \
                "plugin_desc[plugin_name=effective_interaction_set_status].alive", 1)

        ### 广告
        ###### 广告桩
        feedbsdata = FeedAsFeedProxyStubData()
        update = [\
            ### cpc广告(普通广告)
            # 命中media词表，没命中cust词表
            # 命中media + cust词表，但comp_price不符合
            # 命中media + cust词表，com_price符合，但排序没排第一
            # 命中media + cust词表，comp_price符合，排序adcpm排第一获得溢价
            {"idea_id":222, "bid":32, "ad_type":188, "bid_type": 1,
                "user_id":222, "plan_id": 211, "unit_id": 211, "entity_id": 22211, 
                "winfo_id": 211, "match_type": 0, "mining_type": 22, "trans_type": 4},
            {"idea_id":333, "bid":10, "ad_type":188, "bid_type": 1,
                "user_id":333, "plan_id": 311, "unit_id": 311, "entity_id": 33311,
                "winfo_id": 311, "match_type": 0, "mining_type": 33},
            {"idea_id":444, "bid":32, "ad_type":188, "bid_type": 1,
                "user_id":444, "plan_id": 411, "unit_id": 411, "entity_id": 44411,
                "winfo_id": 311, "match_type": 0, "mining_type": 44},
            {"idea_id":555, "bid":33, "ad_type":188, "bid_type": 1,
                "user_id":555, "plan_id": 511, "unit_id": 511, "entity_id": 55511,
                "winfo_id": 511, "match_type": 0, "mining_type": 55},
            ]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        ### 刷次映射档位词表
        bes_compet_shuaci_dict = BesCompetShuaciDict()
        bes_compet_shuaci_dict.append(**{"cmatch":700, "app_sid":'1288_appsid', "tu":'1288_tu',
            "bes_compet_shuaci_bucket":"[\t10\t1\t20\t2\t30\t3\t]"})
        self.t.feedas.setReloadFile(BesCompetShuaciDict, bes_compet_shuaci_dict)

        ### 竞败媒体词表
        compet_media_new_dict_v2 = CompetMediaNewDictV2()
        compet_media_new_dict_v2.append(**{"cmatch":700, "app_sid":'1288_appsid', "tu":'1288_tu',
            "compet_shuaci_level":1, "compet_dsp":3, "compet_type":3,
            "bid_top_thr_ratio":3.0, "compet_fc_ratio":0.6})
        self.t.feedas.setReloadFile(CompetMediaNewDictV2, compet_media_new_dict_v2)

        ### 竞败客户词表
        compet_cust_new_dict = CompetCustNewDict()
        compet_cust_new_dict.append(**{"cust_id":333, "mining_type":33, "cmatch":700,
            "key_media":'1288_appsid', "roiq_thr":100})
        compet_cust_new_dict.append(**{"cust_id":444, "mining_type":44, "cmatch":700,
            "key_media":'1288_appsid', "roiq_thr":100})
        compet_cust_new_dict.append(**{"cust_id":555, "mining_type":55, "cmatch":700,
            "key_media":'1288_appsid', "roiq_thr":150})
        self.t.feedas.setReloadFile(CompetCustNewDict, compet_cust_new_dict)
        
        install_remark_dict = BesInstalledRemarkDict()
        install_remark_dict.append(**{"userid": 222, "trans_type": 4, "cmatch": 700, "appsid": "1288_appsid", \
                "roiq": 10, "pv_limit": 6, "installed_remark": 1})
        self.t.feedas.setReloadFile(BesInstalledRemarkDict, install_remark_dict)

        ### roiq
        results = [\
                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},\

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},\

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},\

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},]
        self.t.new_predictor_stub.setFeedBesRoiqData(results)
        
        xbox_tu_dict = BesEfiDeviceXboxTuDict()
        xbox_tu_dict.append(**{"tu": "1288_tu_tu"})
        self.t.feedas.setReloadFile(BesEfiDeviceXboxTuDict, xbox_tu_dict)
        
        mapperdata = FeedAsXboxStubData()
        xboxData1 = {
                "status":"0",
                "result_status":"0",
                "result":{
                    "entity_id": [123, 321]
                }
        }
        xboxInfo = [xboxData1]
        mapperdata.setBesEfiDeviceWhiteList_MapperData(len(xboxInfo), xboxInfo)
        self.t.xboxstub.setMapper(mapperdata)

        ### 发送请求
        self.t.feedas.restart()
        self.t.tester.sendReq()

        # shuaci level
        exp_str = "[handle_data] tu[1288_tu] not in bes_efi_device_xbox_tu_dict, whitelist_xbox will skip"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
    def testBesEfiTuAllowEntityNohit(self):
        """
        testBesEfiTuAllowEntityNohit
        """

        # 基础流量配置
        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"device_id","value":"idfa_test_123"},' \
                '{"key":"refresh_count","value":"5"},' \
                '{"key":"app_sid", "value":"test_appsid"},' \
                '{"key":"A", "value":"3"},' \
                '{"key":"B", "value":"2000.123"},' \
                '{"key":"C", "value":"3"},' \
                '{"key":"S", "value":"0"},' \
                '{"key":"tu", "value":"test_tu"}, {"key": "fenrun_1288", "value_list":[' \
                '{"key":"wi","value":"1288_wi"},' \
                    '{"key":"fn","value":"1288_fn"},' \
                    '{"key":"ctk","value":"1288_ctk"},' \
                    '{"key":"tu","value":"1288_tu"},' \
                    '{"key":"adclass", "value":"1288_adclass"},' \
                    '{"key":"tm","value":"1288_tm"},' \
                    '{"key":"acid","value":"1288_acid"},' \
                    '{"key":"sdk_v","value":"1288_sdkv"},' \
                    '{"key":"ssp","value":"1288_ssp"},' \
                    '{"key":"td","value":"1288_td"},' \
                    '{"key":"ch","value":"1288_ch"},' \
                    '{"key":"nttp","value":"1288_nttp"},' \
                    '{"key":"app_sid","value":"1288_appsid"}]}]}'
        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":4,
            "passport":987654321,
            "refer":"https://xianzhao.refer",
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                    "wnettype:2;ua:hewu_ua_11;" \
                    "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                    "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        confdict = {
            "DYNC_bes_mvp_top_support_simu_log":"1",
            "DYNC_enable_redis_cluster":"1",
            "DYNC_enable_bes_deviceid_pv_group":"1",
            "DYNC_ocpc_click_bid":"1",
            "DYNC_bes_compet_boost": "1",
            "DYNC_bes_compet_boost_v2": "1",
            "DYNC_bes_compet_boost_abcs": "1",
            "DYNC_bes_compet_boost_biaoji": "1",
            "DYNC_bes_compet_boost_shuaci": "1",
            "DYNC_bes_shows_efi_deviceid_limit": "1",
            "DYNC_interaction_with_time_series_shows": "1",
            "DYNC_get_enetity_id_from_proxy": "1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=dedup]." \
                "plugin_desc[plugin_name=dedup_proc].alive", 0)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]." \
                "plugin_desc[plugin_name=effective_interaction_set_status].alive", 1)

        ### 广告
        ###### 广告桩
        feedbsdata = FeedAsFeedProxyStubData()
        update = [\
            ### cpc广告(普通广告)
            # 命中media词表，没命中cust词表
            # 命中media + cust词表，但comp_price不符合
            # 命中media + cust词表，com_price符合，但排序没排第一
            # 命中media + cust词表，comp_price符合，排序adcpm排第一获得溢价
            {"idea_id":222, "bid":32, "ad_type":188, "bid_type": 1,
                "user_id":222, "plan_id": 211, "unit_id": 211, "entity_id": 22211,
                "winfo_id": 211, "match_type": 0, "mining_type": 22, "trans_type": 4},
            {"idea_id":333, "bid":10, "ad_type":188, "bid_type": 1,
                "user_id":333, "plan_id": 311, "unit_id": 311, "entity_id": 33311,
                "winfo_id": 311, "match_type": 0, "mining_type": 33},
            {"idea_id":444, "bid":32, "ad_type":188, "bid_type": 1,
                "user_id":444, "plan_id": 411, "unit_id": 411, "entity_id": 44411,
                "winfo_id": 311, "match_type": 0, "mining_type": 44},
            {"idea_id":555, "bid":33, "ad_type":188, "bid_type": 1,
                "user_id":555, "plan_id": 511, "unit_id": 511, "entity_id": 55511,
                "winfo_id": 511, "match_type": 0, "mining_type": 55},
            ]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        ### 刷次映射档位词表
        bes_compet_shuaci_dict = BesCompetShuaciDict()
        bes_compet_shuaci_dict.append(**{"cmatch":700, "app_sid":'1288_appsid', "tu":'1288_tu',
            "bes_compet_shuaci_bucket":"[\t10\t1\t20\t2\t30\t3\t]"})
        self.t.feedas.setReloadFile(BesCompetShuaciDict, bes_compet_shuaci_dict)

        ### 竞败媒体词表
        compet_media_new_dict_v2 = CompetMediaNewDictV2()
        compet_media_new_dict_v2.append(**{"cmatch":700, "app_sid":'1288_appsid', "tu":'1288_tu',
            "compet_shuaci_level":1, "compet_dsp":3, "compet_type":3,
            "bid_top_thr_ratio":3.0, "compet_fc_ratio":0.6})
        self.t.feedas.setReloadFile(CompetMediaNewDictV2, compet_media_new_dict_v2)

        ### 竞败客户词表
        compet_cust_new_dict = CompetCustNewDict()
        compet_cust_new_dict.append(**{"cust_id":333, "mining_type":33, "cmatch":700,
            "key_media":'1288_appsid', "roiq_thr":100})
        compet_cust_new_dict.append(**{"cust_id":444, "mining_type":44, "cmatch":700,
            "key_media":'1288_appsid', "roiq_thr":100})
        compet_cust_new_dict.append(**{"cust_id":555, "mining_type":55, "cmatch":700,
            "key_media":'1288_appsid', "roiq_thr":150})
        self.t.feedas.setReloadFile(CompetCustNewDict, compet_cust_new_dict)
        
        install_remark_dict = BesInstalledRemarkDict()
        install_remark_dict.append(**{"userid": 222, "trans_type": 4, "cmatch": 700, "appsid": "1288_appsid", \
                "roiq": 10, "pv_limit": 6, "installed_remark": 1})
        self.t.feedas.setReloadFile(BesInstalledRemarkDict, install_remark_dict)

        ### roiq
        results = [\
                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},\

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},\

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},\

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},]
        self.t.new_predictor_stub.setFeedBesRoiqData(results)
        
        xbox_tu_dict = BesEfiDeviceXboxTuDict()
        xbox_tu_dict.append(**{"tu": "1288_tu"})
        self.t.feedas.setReloadFile(BesEfiDeviceXboxTuDict, xbox_tu_dict)
        
        mapperdata = FeedAsXboxStubData()
        xboxData1 = {
                "status":"0",
                "result_status":"0",
                "result":{
                    "entity_id": [123, 321]
                }
        }
        xboxInfo = [xboxData1]
        mapperdata.setBesEfiDeviceWhiteList_MapperData(len(xboxInfo), xboxInfo)
        self.t.xboxstub.setMapper(mapperdata)

        ### 发送请求
        self.t.feedas.restart()
        self.t.tester.sendReq()

        # shuaci level
        exp_str = "handle_data] tu[1288_tu] in bes_efi_device_xbox_tu_dict, bes_efi_device_whitelist_xbox will func"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "[handle_data] user_xbox_center, register_request table_name:bes-effectvie-inter-device-whitelist"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "[fill_request] add bes_effectvie_inter_device_whitelist key "\
                "succ:[v2_8a1234cc-abcd-efgh-b913-cc33dd77c5d5]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "[fill_request] xbox BesEfiDeviceWhiteListRequest add key_size[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "[parse_response] xbox response size[2], data=[entity_id"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "[parse_response] res index[0] entity_id[123]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "[parse_response] res index[1] entity_id[321]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "[effective_interaction_set_status] entityid[22211] not in shows whitelist_size[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "[effective_interaction_set_status] entityid[33311] not in shows whitelist_size[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
    def testBesEfiTuAllowEntityShowMock(self):
        """
        testBesEfiTuAllowEntityShowMock
        """

        # 基础流量配置
        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"device_id","value":"idfa_test_123"},' \
                '{"key":"refresh_count","value":"5"},' \
                '{"key":"app_sid", "value":"test_appsid"},' \
                '{"key":"A", "value":"3"},' \
                '{"key":"B", "value":"2000.123"},' \
                '{"key":"C", "value":"3"},' \
                '{"key":"S", "value":"0"},' \
                '{"key":"tu", "value":"test_tu"}, {"key": "fenrun_1288", "value_list":[' \
                '{"key":"wi","value":"1288_wi"},' \
                    '{"key":"fn","value":"1288_fn"},' \
                    '{"key":"ctk","value":"1288_ctk"},' \
                    '{"key":"tu","value":"1288_tu"},' \
                    '{"key":"adclass", "value":"1288_adclass"},' \
                    '{"key":"tm","value":"1288_tm"},' \
                    '{"key":"acid","value":"1288_acid"},' \
                    '{"key":"sdk_v","value":"1288_sdkv"},' \
                    '{"key":"ssp","value":"1288_ssp"},' \
                    '{"key":"td","value":"1288_td"},' \
                    '{"key":"ch","value":"1288_ch"},' \
                    '{"key":"nttp","value":"1288_nttp"},' \
                    '{"key":"app_sid","value":"1288_appsid"}]}]}'
        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":4,
            "passport":987654321,
            "refer":"https://xianzhao.refer",
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                    "wnettype:2;ua:hewu_ua_11;" \
                    "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                    "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        confdict = {
            "DYNC_bes_mvp_top_support_simu_log":"1",
            "DYNC_enable_redis_cluster":"1",
            "DYNC_enable_bes_deviceid_pv_group":"1",
            "DYNC_ocpc_click_bid":"1",
            "DYNC_bes_compet_boost": "1",
            "DYNC_bes_compet_boost_v2": "1",
            "DYNC_bes_compet_boost_abcs": "1",
            "DYNC_bes_compet_boost_biaoji": "1",
            "DYNC_bes_compet_boost_shuaci": "1",
            "DYNC_bes_shows_efi_deviceid_limit": "1",
            "DYNC_interaction_with_time_series_shows": "1",
            "DYNC_get_enetity_id_from_proxy": "1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=dedup]." \
                "plugin_desc[plugin_name=dedup_proc].alive", 0)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]." \
                "plugin_desc[plugin_name=effective_interaction_set_status].alive", 1)

        ### 广告
        ###### 广告桩
        feedbsdata = FeedAsFeedProxyStubData()
        update = [\
            ### cpc广告(普通广告)
            # 命中media词表，没命中cust词表
            # 命中media + cust词表，但comp_price不符合
            # 命中media + cust词表，com_price符合，但排序没排第一
            # 命中media + cust词表，comp_price符合，排序adcpm排第一获得溢价
            {"idea_id":222, "bid":32, "ad_type":188, "bid_type": 1,
                "user_id":222, "plan_id": 211, "unit_id": 211, "entity_id": 22211,
                "winfo_id": 211, "match_type": 0, "mining_type": 22, "trans_type": 4},
            {"idea_id":333, "bid":10, "ad_type":188, "bid_type": 1,
                "user_id":333, "plan_id": 311, "unit_id": 311, "entity_id": 33311,
                "winfo_id": 311, "match_type": 0, "mining_type": 33},
            {"idea_id":444, "bid":32, "ad_type":188, "bid_type": 1,
                "user_id":444, "plan_id": 411, "unit_id": 411, "entity_id": 44411,
                "winfo_id": 311, "match_type": 0, "mining_type": 44},
            {"idea_id":555, "bid":33, "ad_type":188, "bid_type": 1,
                "user_id":555, "plan_id": 511, "unit_id": 511, "entity_id": 55511,
                "winfo_id": 511, "match_type": 0, "mining_type": 55},
            ]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        ### 刷次映射档位词表
        bes_compet_shuaci_dict = BesCompetShuaciDict()
        bes_compet_shuaci_dict.append(**{"cmatch":700, "app_sid":'1288_appsid', "tu":'1288_tu',
            "bes_compet_shuaci_bucket":"[\t10\t1\t20\t2\t30\t3\t]"})
        self.t.feedas.setReloadFile(BesCompetShuaciDict, bes_compet_shuaci_dict)

        ### 竞败媒体词表
        compet_media_new_dict_v2 = CompetMediaNewDictV2()
        compet_media_new_dict_v2.append(**{"cmatch":700, "app_sid":'1288_appsid', "tu":'1288_tu',
            "compet_shuaci_level":1, "compet_dsp":3, "compet_type":3,
            "bid_top_thr_ratio":3.0, "compet_fc_ratio":0.6})
        self.t.feedas.setReloadFile(CompetMediaNewDictV2, compet_media_new_dict_v2)

        ### 竞败客户词表
        compet_cust_new_dict = CompetCustNewDict()
        compet_cust_new_dict.append(**{"cust_id":333, "mining_type":33, "cmatch":700,
            "key_media":'1288_appsid', "roiq_thr":100})
        compet_cust_new_dict.append(**{"cust_id":444, "mining_type":44, "cmatch":700,
            "key_media":'1288_appsid', "roiq_thr":100})
        compet_cust_new_dict.append(**{"cust_id":555, "mining_type":55, "cmatch":700,
            "key_media":'1288_appsid', "roiq_thr":150})
        self.t.feedas.setReloadFile(CompetCustNewDict, compet_cust_new_dict)
        
        shows_series_dict = EffectiveInteractionShowsSeriesDict()
        shows_series_dict.append(**{"id_tag": 2, "ad_id": 222, "flow": "1288_tu", "miningtype": 0,
            "q_tag": 2, "q_thr": 12345, "pv_limit": 10, "time_series": "20#30#40"})
        shows_series_dict.append(**{"id_tag": 2, "ad_id": 444, "flow": "1288_tu", "miningtype": 0,
            "q_tag": 4, "q_thr": 12345, "pv_limit": 10, "time_series": "21#31#41"})
        self.t.feedas.setReloadFile(EffectiveInteractionShowsSeriesDict, shows_series_dict)

        ### roiq
        results = [\
                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},\

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},\

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},\

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},]
        self.t.new_predictor_stub.setFeedBesRoiqData(results)
        
        xbox_tu_dict = BesEfiDeviceXboxTuDict()
        xbox_tu_dict.append(**{"tu": "1288_tu"})
        self.t.feedas.setReloadFile(BesEfiDeviceXboxTuDict, xbox_tu_dict)
        
        mapperdata = FeedAsXboxStubData()
        xboxData1 = {
                "status":"0",
                "result_status":"0",
                "result":{
                    "entity_id": [22211, 44411]
                }
        }
        xboxInfo = [xboxData1]
        mapperdata.setBesEfiDeviceWhiteList_MapperData(len(xboxInfo), xboxInfo)
        self.t.xboxstub.setMapper(mapperdata)

        ### 发送请求
        self.t.feedas.restart()
        self.t.tester.sendReq()

        # shuaci level
        exp_str = "handle_data] tu[1288_tu] in bes_efi_device_xbox_tu_dict, bes_efi_device_whitelist_xbox will func"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        # exp_str = "[handle_data] user_xbox_center, register_request table_name:bes-effectvie-inter-device-whitelist"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        # exp_str = "[fill_request] add bes_effectvie_inter_device_whitelist key "\
        #         "succ:[v2_8a1234cc-abcd-efgh-b913-cc33dd77c5d5]"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        # exp_str = "[fill_request] xbox BesEfiDeviceWhiteListRequest add key_size[1]"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        # exp_str = "[parse_response] xbox response size[2], data=[entity_id"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        # exp_str = "[parse_response] res index[0] entity_id[22211]"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        # exp_str = "[parse_response] res index[1] entity_id[44411]"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        # exp_str = "[effective_interaction_set_status] hit effective_interaction_shows_series, adv[211] "\
        #         "appsid[1288_appsid] tu[1288_tu] q_thr[12345] pv_limit[10] "\
        #         "time_series[20#30#40] allow_minintype[22], q_tag[2]"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        # exp_str = "[effective_interaction_set_status] userid[222] unitid[211] effective_shows use_mockcvrq[0] "\
        #         "use_ctrq[0], appsid[1288_appsid] tu[1288_tu] deviceid_pv[3] ctrq[100000] roiq[2000], "\
        #         "mock_cvrq[0] bes_effective_interaction[2] with time_series[20#30#40]."
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        # exp_str = "simulation: adv idea_id[222] set allow_shows_interaction[1] bes_effective_q_tag[2]"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        # exp_str = "[effective_interaction_set_status] entityid[33311] not in shows whitelist_size[2]"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        # exp_str = "[effective_interaction_set_status] hit effective_interaction_shows_series, adv[411] "\
        #         "appsid[1288_appsid] tu[1288_tu] q_thr[12345] pv_limit[10] "\
        #         "time_series[21#31#41] allow_minintype[44], q_tag[4]"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        # exp_str = "[effective_interaction_set_status] userid[444] unitid[411] effective_shows_series qtag[4] wrong."
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        # exp_str = "[effective_interaction_set_status] userid[444] unitid[411] effective_shows use_mockcvrq[0] "\
        #         "use_ctrq[0], appsid[1288_appsid] tu[1288_tu] deviceid_pv[3] ctrq[100000] roiq[2000], "\
        #         "mock_cvrq[0] bes_effective_interaction[0] with time_series[]"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        # exp_str = "[effective_interaction_set_status] entityid[55511] not in shows whitelist_size[2]"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        # exp_str = "simulation: adv idea_id[333] set allow_shows_interaction[0] bes_effective_q_tag[0]"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        # exp_str = "simulation: adv idea_id[444] set allow_shows_interaction[1] bes_effective_q_tag[0]"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        # exp_str = "simulation: adv idea_id[555] set allow_shows_interaction[0] bes_effective_q_tag[0]"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
