#!/usr/bin/env python
# -*- coding: utf-8 -*-
"""
@author: yuheng02
@copyright: Baidu Inc
@date: 20231129
"""
from lib.feedasmodule.feedas_import import *
import time

class TestBesEffectiveInterFlowEffect(FeedAsCase):
    """
    TestBesEffectiveInterFlowEffect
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
                '{"key":"fc_mt_whitelist_new","value_list":[' \
                '{"key":"mt_id_1", "value":"3177"},' \
                '{"key":"mt_id_2", "value":"3177"}]},'\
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
                                        "show_src_exp_conf[src_id=1288].exper[exper_id=0].truncate_num", 12)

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



    def testEffectiveInteractionTime(self):
        """
        testEffectiveInteractionTime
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
            "DYNC_bes_effective_inter_time_append": "1"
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
                "user_id":222, "plan_id": 211, "unit_id": 211,
                "winfo_id": 211, "match_type": 0, "mining_type": 22},
            {"idea_id":333, "bid":10, "ad_type":188, "bid_type": 1,
                "user_id":333, "plan_id": 311, "unit_id": 311,
                "winfo_id": 311, "match_type": 0, "mining_type": 33},
            {"idea_id":444, "bid":32, "ad_type":188, "bid_type": 1,
                "user_id":444, "plan_id": 411, "unit_id": 411,
                "winfo_id": 311, "match_type": 0, "mining_type": 44},
            {"idea_id":555, "bid":33, "ad_type":188, "bid_type": 1,
                "user_id":555, "plan_id": 511, "unit_id": 511,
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
        
        flow_dict = EffectiveInteractionTimeDict()
        flow_dict.append(**{"id_tag": 4, "ad_id": 211, "flow": "1288_tu", \
                "miningtype": 0, "roiq_thr": 10, "pv_limit": 6, "effective_time": 20})
        self.t.feedas.setReloadFile(EffectiveInteractionTimeDict, flow_dict)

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

        ### 发送请求
        self.t.feedas.restart()
        self.t.tester.sendReq()

        # shuaci level
        exp_str = "bes_deviceid_pv[2], bes_shuaci_level[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "[effective_interaction_set_status] hit effective_interaction_time_dict, adv[211] "\
                "appsid[1288_appsid] tu[1288_tu] roiq_thr[10] pv_limit[6] time[20] allow_minintype[22]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        # exp_str = "[effective_interaction_set_status] adv[211] appsid[1288_appsid] tu[1288_tu] "\
        #         "deviceid_pv[3] roiq[2000], bes_effective_interaction[1] with time[20]"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "[effective_interaction_set_status] miss effective_interaction_time_dict, adv[311] "\
                "appsid[1288_appsid] tu[1288_tu]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
    def test_effective_interaction_on_shows(self):
        """
        test_effective_interaction_on_shows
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

        self.t.feedas.setGflag("bda_test", "yes")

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
            "DYNC_bes_effective_inter_time_append": "1",
            "DYNC_effective_interaction_on_shows": "1",
            "DYNC_fix_effective_interaction_on_shows": "1",
            "DYNC_enable_mock_time_in_mockq_on_shows":"1",
            "DYNC_effectvie_interaction_append_mock_cvrq":"1",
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
                "user_id":222, "plan_id": 211, "unit_id": 211,
                "winfo_id": 211, "match_type": 0, "mining_type": 22},
            {"idea_id":333, "bid":10, "ad_type":188, "bid_type": 1,
                "user_id":333, "plan_id": 311, "unit_id": 311,
                "winfo_id": 311, "match_type": 0, "mining_type": 33},
            {"idea_id":444, "bid":32, "ad_type":188, "bid_type": 1,
                "user_id":444, "plan_id": 411, "unit_id": 411,
                "winfo_id": 311, "match_type": 0, "mining_type": 44},
            {"idea_id":555, "bid":33, "ad_type":188, "bid_type": 1,
                "user_id":555, "plan_id": 511, "unit_id": 511,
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
        
        flow_dict = EffectiveInteractionTimeDict()
        flow_dict.append(**{"id_tag": 4, "ad_id": 211, "flow": "1288_tu", \
                "miningtype": 0, "roiq_thr": 10, "pv_limit": 6, "effective_time": 20})
        self.t.feedas.setReloadFile(EffectiveInteractionTimeDict, flow_dict)

        flow_dictnew = EffectiveInteractionOnShowsDict()
        flow_dictnew.append(**{"level": 2, "unitid": 211, "flow": "1288_tu", \
                "miningtype": 0, "roiq_thr": 0, "pv_limit": 6, "effective_time": 20, "effective_type": 2})
        flow_dictnew.append(**{"level": 2, "unitid": 311, "flow": "1288_tu", \
                "miningtype": 0, "roiq_thr": 0, "pv_limit": 6, "effective_time": 20, "effective_type": 2})
        self.t.feedas.setReloadFile(EffectiveInteractionOnShowsDict, flow_dictnew)

        ### roiq
        results = [\
                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0, "pv": 1, "is_pv_conf": False}]},\

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0, "pv": 1, "is_pv_conf": False}]},\

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0, "pv": 1, "is_pv_conf": False}]},\

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0, "pv": 1, "is_pv_conf": False}]},]
        self.t.new_predictor_stub.setFeedBesRoiqData(results)

        ### 发送请求
        self.t.feedas.restart()
        self.t.tester.sendReq()
        
        exp_str = "adv[222] hit effective_interaction_time_dict, userid[222] unitid[211] "\
              "appsid[1288_appsid] tu[1288_tu] roiq_thr[0] pv_limit[6] time[20] allow_minintype[22]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "adv[333] hit effective_interaction_time_dict, userid[333] unitid[311] "\
                "appsid[1288_appsid] tu[1288_tu] roiq_thr[0] pv_limit[6] time[20] allow_minintype[33]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "adv[444] userid[444] unitid[411] appsid[1288_appsid] tu[1288_tu] "\
                "deviceid_pv[3] roiq[0] miss shows effective."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "adv[555] userid[555] unitid[511] appsid[1288_appsid] tu[1288_tu] "\
                "deviceid_pv[3] roiq[0] miss shows effective."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "userid[222] unitid[211] use mockq_time[21] with mockq_bucket[0]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_effective_interaction_with_ctrq(self):
        """
        test_effective_interaction_with_ctrq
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
            "DYNC_bes_effective_inter_time_append": "1",
            "DYNC_effective_interaction_on_shows": "1",
            "DYNC_get_enetity_id_from_proxy":"1",
            "DYNC_effectvie_interaction_with_ctrq": "1",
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
                "user_id":222, "plan_id": 211, "unit_id": 211, "entity_id": 10001,
                "winfo_id": 211, "match_type": 0, "mining_type": 22},
            {"idea_id":333, "bid":10, "ad_type":188, "bid_type": 1,
                "user_id":333, "plan_id": 311, "unit_id": 311, "entity_id": 10002,
                "winfo_id": 311, "match_type": 0, "mining_type": 33},
            {"idea_id":444, "bid":32, "ad_type":188, "bid_type": 1,
                "user_id":444, "plan_id": 411, "unit_id": 411, "entity_id": 10003,
                "winfo_id": 311, "match_type": 0, "mining_type": 44},
            {"idea_id":555, "bid":33, "ad_type":188, "bid_type": 1,
                "user_id":555, "plan_id": 511, "unit_id": 511, "entity_id": 10004,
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
        
        flow_dict = EffectiveInteractionTimeDict()
        flow_dict.append(**{"id_tag": 4, "ad_id": 211, "flow": "1288_tu", \
                "miningtype": 0, "roiq_thr": 10, "pv_limit": 6, "effective_time": 20})
        self.t.feedas.setReloadFile(EffectiveInteractionTimeDict, flow_dict)

        flow_dictnew = EffectiveInteractionOnShowsDict()
        flow_dictnew.append(**{"level": 2, "unitid": 211, "flow": "1288_tu", \
                "miningtype": 0, "roiq_thr": 10, "pv_limit": 6, "effective_time": 20, "effective_type": 2})
        flow_dictnew.append(**{"level": 2, "unitid": 311, "flow": "1288_tu", \
                "miningtype": 0, "roiq_thr": 10, "pv_limit": 6, "effective_time": 20, "effective_type": 2})
        self.t.feedas.setReloadFile(EffectiveInteractionOnShowsDict, flow_dictnew)

        effective_interaction_ctrq_whitelist = EffectiveInteractionCtrqWhitelist()
        effective_interaction_ctrq_whitelist.append(**{"entity_id": 10001, "userid": 222, "appsid": "*", \
                "tu": "*", "miningtype": 0})
        effective_interaction_ctrq_whitelist.append(**{"entity_id": 10002, "userid": 333, "appsid": "1288_appsid", \
                "tu": "1288_tu", "miningtype": 33})
        self.t.feedas.setReloadFile(EffectiveInteractionCtrqWhitelist, effective_interaction_ctrq_whitelist)

        ###### ctrq
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":222, "ctrq":8})
        idea_ctrq_dict.append(**{"idea_id":333, "ctrq":100})
        idea_ctrq_dict.append(**{"idea_id":444, "ctrq":100})
        idea_ctrq_dict.append(**{"idea_id":555, "ctrq":100})
        self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)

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

        ### 发送请求
        self.t.feedas.restart()
        self.t.tester.sendReq()
        
        # exp_str = "adv[222] use_ctrq_for_effective_inter[1], appsid[1288_appsid] tu[1288_tu] miningtype[22]"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        # exp_str = "adv[222] userid[222] unitid[211] use_ctrq_for_effective_inter[1], appsid[1288_appsid] "\
        #         "tu[1288_tu] deviceid_pv[3] ctrq[8] roiq[2000], bes_effective_interaction[0] with time[0]."
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        # exp_str = "adv[333] use_ctrq_for_effective_inter[1], appsid[1288_appsid] tu[1288_tu] miningtype[33]"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # exp_str = "adv[333] userid[333] unitid[311] use_ctrq_for_effective_inter[1], appsid[1288_appsid] "\
        #         "tu[1288_tu] deviceid_pv[3] ctrq[100] roiq[2000], bes_effective_interaction[2] with time[20]"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_effective_interaction_with_ctrq_eshow_mock(self):
        """
        test_effective_interaction_with_ctrq_eshow_mock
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
            "DYNC_get_enetity_id_from_proxy":"1",
            "DYNC_bes_effective_inter_time_append": "1",
            "DYNC_effectvie_interaction_with_ctrq": "1",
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
                "user_id":222, "plan_id": 211, "unit_id": 211, "entity_id": 10001,
                "winfo_id": 211, "match_type": 0, "mining_type": 22},
            {"idea_id":333, "bid":10, "ad_type":188, "bid_type": 1,
                "user_id":333, "plan_id": 311, "unit_id": 311, "entity_id": 10002,
                "winfo_id": 311, "match_type": 0, "mining_type": 33},
            {"idea_id":444, "bid":32, "ad_type":188, "bid_type": 1,
                "user_id":444, "plan_id": 411, "unit_id": 411, "entity_id": 10003,
                "winfo_id": 311, "match_type": 0, "mining_type": 44},
            {"idea_id":555, "bid":33, "ad_type":188, "bid_type": 1,
                "user_id":555, "plan_id": 511, "unit_id": 511, "entity_id": 10004,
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
        
        flow_dict = EffectiveInteractionTimeDict()
        flow_dict.append(**{"id_tag": 4, "ad_id": 211, "flow": "1288_tu", \
                "miningtype": 0, "roiq_thr": 10, "pv_limit": 6, "effective_time": 20})
        self.t.feedas.setReloadFile(EffectiveInteractionTimeDict, flow_dict)

        effective_interaction_ctrq_whitelist = EffectiveInteractionCtrqWhitelist()
        effective_interaction_ctrq_whitelist.append(**{"entity_id": 10001, "userid": 222, "appsid": "*", \
                "tu": "*", "miningtype": 0})
        effective_interaction_ctrq_whitelist.append(**{"entity_id": 10002, "userid": 333, "appsid": "1288_appsid", \
                "tu": "1288_tu", "miningtype": 33})
        self.t.feedas.setReloadFile(EffectiveInteractionCtrqWhitelist, effective_interaction_ctrq_whitelist)

        ###### ctrq
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":222, "ctrq":11})
        idea_ctrq_dict.append(**{"idea_id":333, "ctrq":100})
        idea_ctrq_dict.append(**{"idea_id":444, "ctrq":100})
        idea_ctrq_dict.append(**{"idea_id":555, "ctrq":100})
        self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)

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

        ### 发送请求
        self.t.feedas.restart()
        self.t.tester.sendReq()

        # exp_str = "adv[222] use_ctrq_for_effective_inter[1], appsid[1288_appsid] tu[1288_tu] miningtype[22]"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        # exp_str = "adv[222] userid[222] unitid[211] use_ctrq_for_effective_inter[1], appsid[1288_appsid] "\
        #       "tu[1288_tu] deviceid_pv[3] ctrq[11] roiq[2000], bes_effective_interaction[1] with time[20]"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_effective_interaction_with_mock_cvrq(self):
        """
        test_effective_interaction_with_mock_cvrq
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
            "DYNC_get_enetity_id_from_proxy":"1",
            "DYNC_bes_effective_inter_time_append": "1",
            "DYNC_effectvie_interaction_with_ctrq": "1",
            "DYNC_mock_cvrq_feasign_weight_fix_dict": "1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 43)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].gid", 43)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].product_type", "5")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "src_id_conf[1].src_id", 1288)
        self.t.feedas.ModifyConfByCfmod("show_control_exp", \
                                        "show_src_exp_conf[src_id=1288].exper[exper_id=0].truncate_num", 12)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=dedup]." \
                "plugin_desc[plugin_name=dedup_proc].alive", 0)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]." \
                "plugin_desc[plugin_name=effective_interaction_set_status].alive", 1)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]." \
                "plugin_desc[plugin_name=cal_mock_cvrq].alive", 1)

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
                "user_id":222, "plan_id": 211, "unit_id": 211, "entity_id": 10001,
                "winfo_id": 211, "match_type": 0, "mining_type": 22},
            {"idea_id":333, "bid":10, "ad_type":188, "bid_type": 1,
                "user_id":333, "plan_id": 311, "unit_id": 311, "entity_id": 10002,
                "winfo_id": 311, "match_type": 0, "mining_type": 33},
            {"idea_id":444, "bid":32, "ad_type":188, "bid_type": 1,
                "user_id":444, "plan_id": 411, "unit_id": 411, "entity_id": 10003,
                "winfo_id": 311, "match_type": 0, "mining_type": 44},
            {"idea_id":555, "bid":33, "ad_type":188, "bid_type": 1,
                "user_id":555, "plan_id": 511, "unit_id": 511, "entity_id": 10004,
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
        
        flow_dict = EffectiveInteractionTimeDict()
        flow_dict.append(**{"id_tag": 4, "ad_id": 211, "flow": "1288_tu", \
                "miningtype": 0, "roiq_thr": 10, "pv_limit": 6, "effective_time": 20})
        self.t.feedas.setReloadFile(EffectiveInteractionTimeDict, flow_dict)

        effective_interaction_ctrq_whitelist = EffectiveInteractionCtrqWhitelist()
        effective_interaction_ctrq_whitelist.append(**{"entity_id": 10001, "userid": 222, "appsid": "*", \
                "tu": "*", "miningtype": 0})
        effective_interaction_ctrq_whitelist.append(**{"entity_id": 10002, "userid": 333, "appsid": "1288_appsid", \
                "tu": "1288_tu", "miningtype": 33})
        self.t.feedas.setReloadFile(EffectiveInteractionCtrqWhitelist, effective_interaction_ctrq_whitelist)

        ###### ctrq
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":222, "ctrq":11})
        idea_ctrq_dict.append(**{"idea_id":333, "ctrq":100})
        idea_ctrq_dict.append(**{"idea_id":444, "ctrq":100})
        idea_ctrq_dict.append(**{"idea_id":555, "ctrq":100})
        self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)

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

        ### 发送请求
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str_list  = ["slot[2] key[1288_tu] feasign[16071728377098509923]",
                        "weight_sum[0.433594]",
                        "slot[16] key1[9503859080872472670] key2[1500025424144302080] feasign[13152498202973042915]",
                        "mock cvrq pair schem ctrq[11], weight[-111], mock_cvrq_weight[3.622416]"]
        for exp_str in exp_str_list:
                AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_effective_interaction_with_mock_cvrq_2(self):
        """
        test_effective_interaction_with_mock_cvrq_2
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
        self.t.feedas.setGflag("bda_test", "yes")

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
            "DYNC_get_enetity_id_from_proxy":"1",
            "DYNC_bes_effective_inter_time_append": "1",
            "DYNC_effectvie_interaction_with_ctrq": "1",
            "DYNC_effectvie_interaction_append_mock_cvrq": "1",
            "DYNC_enable_mock_time_in_mockq":"1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=dedup]." \
                "plugin_desc[plugin_name=dedup_proc].alive", 0)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]." \
                "plugin_desc[plugin_name=effective_interaction_set_status].alive", 1)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]." \
                "plugin_desc[plugin_name=cal_mock_cvrq].alive", 1)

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
                "user_id":222, "plan_id": 211, "unit_id": 211, "entity_id": 10001,
                "winfo_id": 211, "match_type": 0, "mining_type": 22},
            {"idea_id":333, "bid":10, "ad_type":188, "bid_type": 1,
                "user_id":333, "plan_id": 311, "unit_id": 311, "entity_id": 10002,
                "winfo_id": 311, "match_type": 0, "mining_type": 33},
            {"idea_id":444, "bid":32, "ad_type":188, "bid_type": 1,
                "user_id":444, "plan_id": 411, "unit_id": 411, "entity_id": 10003,
                "winfo_id": 311, "match_type": 0, "mining_type": 44},
            {"idea_id":555, "bid":33, "ad_type":188, "bid_type": 1,
                "user_id":555, "plan_id": 511, "unit_id": 511, "entity_id": 10004,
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
        
        flow_dict = EffectiveInteractionTimeDict()
        flow_dict.append(**{"id_tag": 4, "ad_id": 211, "flow": "1288_tu", \
                "miningtype": 0, "roiq_thr": 10, "pv_limit": 6, "effective_time": 20})
        flow_dict.append(**{"id_tag": 2, "ad_id": 333, "flow": "1288_tu", \
                "miningtype": 0, "roiq_thr": 1000, "pv_limit": 1000, "effective_time": 20})
        self.t.feedas.setReloadFile(EffectiveInteractionTimeDict, flow_dict)

        # effective_interaction_ctrq_whitelist = EffectiveInteractionCtrqWhitelist()
        # effective_interaction_ctrq_whitelist.append(**{"entity_id": 10001, "userid": 222, "appsid": "*", \
        #         "tu": "*", "miningtype": 0})
        # effective_interaction_ctrq_whitelist.append(**{"entity_id": 10002, "userid": 333, "appsid": "1288_appsid", \
        #         "tu": "1288_tu", "miningtype": 33})
        # self.t.feedas.setReloadFile(EffectiveInteractionCtrqWhitelist, effective_interaction_ctrq_whitelist)

        effective_interaction_mockcvrq_whitelist = EffectiveInteractionMockCvrqWhitelist()
        effective_interaction_mockcvrq_whitelist.append(**{"entity_id": 10001, "userid": 222, "appsid": "*", \
                "tu": "*", "miningtype": 0})
        effective_interaction_mockcvrq_whitelist.append(**{"entity_id": 10002, "userid": 333, "appsid": "1288_appsid", \
                "tu": "1288_tu", "miningtype": 33})
        self.t.feedas.setReloadFile(EffectiveInteractionMockCvrqWhitelist, effective_interaction_mockcvrq_whitelist)

        ###### ctrq
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":222, "ctrq":11})
        idea_ctrq_dict.append(**{"idea_id":333, "ctrq":100})
        idea_ctrq_dict.append(**{"idea_id":444, "ctrq":100})
        idea_ctrq_dict.append(**{"idea_id":555, "ctrq":100})
        self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)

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

        ### 发送请求
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str_list  = [
            "slot[2] key[1288_tu] feasign[16071728377098509923]",
            "weight_sum[0.433594]",
            "slot[16] key1[9503859080872472670] key2[1500025424144302080] feasign[13152498202973042915]",
            "mock cvrq pair schem ctrq[11], weight[111], mock_cvrq_weight[1.147115]",
            "adv[222] set mock_cvrq[531318]",
            "adv[333] set mock_cvrq[590180]",
        #     "userid[222] unitid[211] effective_inter use_mockcvrq[1] use_ctrq[0], appsid[1288_appsid] tu[1288_tu] "\
        #         "deviceid_pv[3] ctrq[11] roiq[2000], mock_cvrq[531318] bes_effective_interaction[1] with time[20].",
        #     "userid[333] unitid[311] effective_inter use_mockcvrq[1] use_ctrq[0], appsid[1288_appsid] tu[1288_tu] "\
        #         "deviceid_pv[3] ctrq[100] roiq[2000], mock_cvrq[590180] bes_effective_interaction[1] with time[20].",
            "userid[222] unitid[211] use mockq_time[21] with mockq_bucket[0].",
            "userid[333] unitid[311] use mockq_time[21] with mockq_bucket[0].",
        ]
        for exp_str in exp_str_list:
                AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def testBesInstalledRemark(self):
        """
        testBesInstalledRemark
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
            "DYNC_effective_interaction_installed_remark": "1"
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
                "user_id":222, "plan_id": 211, "unit_id": 211,
                "winfo_id": 211, "match_type": 0, "mining_type": 22, "trans_type": 4},
            {"idea_id":333, "bid":10, "ad_type":188, "bid_type": 1,
                "user_id":333, "plan_id": 311, "unit_id": 311,
                "winfo_id": 311, "match_type": 0, "mining_type": 33},
            {"idea_id":444, "bid":32, "ad_type":188, "bid_type": 1,
                "user_id":444, "plan_id": 411, "unit_id": 411,
                "winfo_id": 311, "match_type": 0, "mining_type": 44},
            {"idea_id":555, "bid":33, "ad_type":188, "bid_type": 1,
                "user_id":555, "plan_id": 511, "unit_id": 511,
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

        ### 发送请求
        self.t.feedas.restart()
        self.t.tester.sendReq()

        # shuaci level
        exp_str = "bes_deviceid_pv[2], bes_shuaci_level[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "[effective_interaction_set_status] hit bes_installed_remark_dict, user[222] "\
                "trans_type[4] cmatch[700] appsid[1288_appsid], get r_thr[10] pv_limit[6] "\
                "remark[1], with deviceid_pv[3] roiq[2000] set adv_remark[1]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
    def test_effective_interaction_with_time_series(self):
        """
        test_effective_interaction_with_time_series
        1. time mock series
        2. single mock
        """

        # 基础流量配置
        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"device_id","value":"idfa_test_123"},' \
                '{"key":"fc_mt_whitelist_new","value_list":[' \
                '{"key":"mt_id_1", "value":"3177"},' \
                '{"key":"mt_id_2", "value":"3177"}]},'\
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
            "DYNC_get_enetity_id_from_proxy":"1",
            "DYNC_bes_effective_inter_time_append": "1",
            "DYNC_effectvie_interaction_with_ctrq": "1",
            "DYNC_effectvie_interaction_append_mock_cvrq": "1",
            "DYNC_enable_effectvie_interaction_time_series": "1",
            "DYNC_enable_effectvie_tag_to_asp": "1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=dedup]." \
                "plugin_desc[plugin_name=dedup_proc].alive", 0)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]." \
                "plugin_desc[plugin_name=effective_interaction_set_status].alive", 1)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]." \
                "plugin_desc[plugin_name=cal_mock_cvrq].alive", 1)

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
                "user_id":222, "plan_id": 211, "unit_id": 211, "entity_id": 10001,
                "winfo_id": 211, "match_type": 0, "mining_type": 22},
            {"idea_id":333, "bid":10, "ad_type":188, "bid_type": 1,
                "user_id":333, "plan_id": 311, "unit_id": 311, "entity_id": 10002,
                "winfo_id": 311, "match_type": 0, "mining_type": 33},
            {"idea_id":444, "bid":32, "ad_type":188, "bid_type": 1,
                "user_id":444, "plan_id": 411, "unit_id": 411, "entity_id": 10003,
                "winfo_id": 311, "match_type": 0, "mining_type": 44},
            {"idea_id":555, "bid":33, "ad_type":188, "bid_type": 1,
                "user_id":555, "plan_id": 511, "unit_id": 511, "entity_id": 10004,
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
        
        flow_dict = EffectiveInteractionTimeDict()
        flow_dict.append(**{"id_tag": 4, "ad_id": 411, "flow": "1288_tu", \
                "miningtype": 0, "roiq_thr": 10, "pv_limit": 6, "effective_time": 20})
        flow_dict.append(**{"id_tag": 4, "ad_id": 511, "flow": "1288_tu", \
                "miningtype": 0, "roiq_thr": 1000, "pv_limit": 1000, "effective_time": 20})
        self.t.feedas.setReloadFile(EffectiveInteractionTimeDict, flow_dict)

        effective_interaction_mockcvrq_whitelist = EffectiveInteractionMockCvrqWhitelist()
        effective_interaction_mockcvrq_whitelist.append(**{"entity_id": 10001, "userid": 222, "appsid": "*", \
                "tu": "*", "miningtype": 0})
        effective_interaction_mockcvrq_whitelist.append(**{"entity_id": 10002, "userid": 333, "appsid": "1288_appsid", \
                "tu": "1288_tu", "miningtype": 33})
        self.t.feedas.setReloadFile(EffectiveInteractionMockCvrqWhitelist, effective_interaction_mockcvrq_whitelist)

        effective_interaction_time_series = EffectiveInteractionTimeSeriesDict()
        effective_interaction_time_series.append(**{"id_tag": 4, "ad_id": 211, "flow": "1288_tu", \
                "miningtype": 0, "q_tag":4, "q_thr": 10, "pv_limit": 6, "time_series": "20#30#40"})
        effective_interaction_time_series.append(**{"id_tag": 2, "ad_id": 333, "flow": "1288_tu", \
                "miningtype": 0, "q_tag":4, "q_thr": 1000, "pv_limit": 1000, "time_series": "20#30#40"})
        self.t.feedas.setReloadFile(EffectiveInteractionTimeSeriesDict, effective_interaction_time_series)

        ###### ctrq
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":222, "ctrq":11})
        idea_ctrq_dict.append(**{"idea_id":333, "ctrq":100})
        idea_ctrq_dict.append(**{"idea_id":444, "ctrq":100})
        idea_ctrq_dict.append(**{"idea_id":555, "ctrq":100})
        self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)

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

        ### 发送请求
        self.t.feedas.restart()
        self.t.tester.sendReq()


        exp_str = "hit effective_interaction_time_series, adv[211] appsid[1288_appsid] tu[1288_tu] q_thr[10] "\
                "pv_limit[6] time_series[20#30#40] allow_minintype[22], q_tag[4]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "hit effective_interaction_time_series, adv[311] appsid[1288_appsid] tu[1288_tu] q_thr[1000] "\
              "pv_limit[1000] time_series[20#30#40] allow_minintype[33], q_tag[4]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "hit effective_interaction_time_dict, adv[411] appsid[1288_appsid] tu[1288_tu] q_thr[10] "\
                "pv_limit[6] time[20] allow_minintype[44]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "hit effective_interaction_time_dict, adv[511] appsid[1288_appsid] tu[1288_tu] q_thr[1000] "\
                "pv_limit[1000] time[20] allow_minintype[55]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "als_log->adv[311], effective_cvrq[590180], effective_q_tag[4], effective_q_whitelist[1_0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "im_ad_print unitid[311] effective_q_whitelist[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "im_ad_print unitid[311] bes_effective_q_tag[4]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[333] set asplog bes_effective_interaction_time[0] effective_interaction_time_series[20#30#40]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_effective_click_defence_with_time_series(self):
        """
        test_effective_click_defence_with_time_series
        """

        # 基础流量配置
        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"device_id","value":"idfa_test_123"},' \
                '{"key":"fc_mt_whitelist_new","value_list":[' \
                '{"key":"mt_id_1", "value":"3177"},' \
                '{"key":"mt_id_2", "value":"3177"}]},'\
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
            "DYNC_get_enetity_id_from_proxy":"1",
            "DYNC_bes_effective_inter_time_append": "1",
            "DYNC_effectvie_interaction_with_ctrq": "1",
            "DYNC_effectvie_interaction_append_mock_cvrq": "1",
            "DYNC_enable_effectvie_interaction_time_series": "1",
            "DYNC_enable_effectvie_tag_to_asp": "1",
            "DYNC_enable_effective_click_defence": "1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=dedup]." \
                "plugin_desc[plugin_name=dedup_proc].alive", 0)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]." \
                "plugin_desc[plugin_name=effective_interaction_set_status].alive", 1)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]." \
                "plugin_desc[plugin_name=cal_mock_cvrq].alive", 1)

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
                "user_id":222, "plan_id": 211, "unit_id": 211, "entity_id": 10001,
                "winfo_id": 211, "match_type": 0, "mining_type": 22},
            {"idea_id":333, "bid":10, "ad_type":188, "bid_type": 1,
                "user_id":333, "plan_id": 311, "unit_id": 311, "entity_id": 10002,
                "winfo_id": 311, "match_type": 0, "mining_type": 33},
            {"idea_id":444, "bid":32, "ad_type":188, "bid_type": 1,
                "user_id":444, "plan_id": 411, "unit_id": 411, "entity_id": 10003,
                "winfo_id": 311, "match_type": 0, "mining_type": 44},
            {"idea_id":555, "bid":33, "ad_type":188, "bid_type": 1,
                "user_id":555, "plan_id": 511, "unit_id": 511, "entity_id": 10004,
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
        
        flow_dict = EffectiveInteractionTimeDict()
        flow_dict.append(**{"id_tag": 4, "ad_id": 411, "flow": "1288_tu", \
                "miningtype": 0, "roiq_thr": 10, "pv_limit": 6, "effective_time": 20})
        flow_dict.append(**{"id_tag": 4, "ad_id": 511, "flow": "1288_tu", \
                "miningtype": 0, "roiq_thr": 1000, "pv_limit": 1000, "effective_time": 20})
        self.t.feedas.setReloadFile(EffectiveInteractionTimeDict, flow_dict)

        effective_interaction_mockcvrq_whitelist = EffectiveInteractionMockCvrqWhitelist()
        effective_interaction_mockcvrq_whitelist.append(**{"entity_id": 10001, "userid": 222, "appsid": "*", \
                "tu": "*", "miningtype": 0})
        effective_interaction_mockcvrq_whitelist.append(**{"entity_id": 10002, "userid": 333, "appsid": "1288_appsid", \
                "tu": "1288_tu", "miningtype": 33})
        self.t.feedas.setReloadFile(EffectiveInteractionMockCvrqWhitelist, effective_interaction_mockcvrq_whitelist)

        effective_click_defence_time_series = EffectiveClickDefenceTimeSeriesDict()
        effective_click_defence_time_series.append(**{"id_tag": 4, "ad_id": 211, "flow": "1288_tu", \
                "miningtype": 0, "q_tag":4, "q_thr": 10, "pv_limit": 6, "time_series": "10", \
                "effective_type": 4})
        effective_click_defence_time_series.append(**{"id_tag": 2, "ad_id": 333, "flow": "1288_tu", \
                "miningtype": 0, "q_tag":4, "q_thr": 1000, "pv_limit": 1000, "time_series": "10",\
                "effective_type": 4})
        self.t.feedas.setReloadFile(EffectiveClickDefenceTimeSeriesDict, effective_click_defence_time_series)

        effective_interaction_time_series = EffectiveInteractionTimeSeriesDict()
        effective_interaction_time_series.append(**{"id_tag": 4, "ad_id": 211, "flow": "1288_tu", \
                "miningtype": 0, "q_tag":4, "q_thr": 10, "pv_limit": 6, "time_series": "20#30"})
        effective_interaction_time_series.append(**{"id_tag": 2, "ad_id": 333, "flow": "1288_tu", \
                "miningtype": 0, "q_tag":4, "q_thr": 1000, "pv_limit": 1000, "time_series": "30#40"})
        self.t.feedas.setReloadFile(EffectiveInteractionTimeSeriesDict, effective_interaction_time_series)

        ###### ctrq
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":222, "ctrq":11})
        idea_ctrq_dict.append(**{"idea_id":333, "ctrq":100})
        idea_ctrq_dict.append(**{"idea_id":444, "ctrq":100})
        idea_ctrq_dict.append(**{"idea_id":555, "ctrq":100})
        self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)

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

        ### 发送请求
        self.t.feedas.restart()
        self.t.tester.sendReq()

        # exp_str = "adv[211] appsid[1288_appsid] tu[1288_tu] hit effective_click_defence, "\
        #     "bes_effective_interaction[5], time_series[20#30_10]."
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_effective_interaction_with_mock_time_cvrq(self):
        """
        test_effective_interaction_with_mock_time_cvrq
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
            "DYNC_get_enetity_id_from_proxy":"1",
            "DYNC_bes_effective_inter_time_append": "1",
            "DYNC_effectvie_interaction_with_ctrq": "1",
            "DYNC_mock_cvrq_feasign_weight_fix_dict": "1",
            "DYNC_enable_mock_time_cvrq": "1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 43)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].gid", 43)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].product_type", "5")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "src_id_conf[1].src_id", 1288)
        self.t.feedas.ModifyConfByCfmod("show_control_exp", \
                                        "show_src_exp_conf[src_id=1288].exper[exper_id=0].truncate_num", 12)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=dedup]." \
                "plugin_desc[plugin_name=dedup_proc].alive", 0)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]." \
                "plugin_desc[plugin_name=effective_interaction_set_status].alive", 1)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]." \
                "plugin_desc[plugin_name=cal_mock_cvrq].alive", 1)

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
                "user_id":222, "plan_id": 211, "unit_id": 211, "entity_id": 10001,
                "winfo_id": 211, "match_type": 0, "mining_type": 22},
            {"idea_id":333, "bid":10, "ad_type":188, "bid_type": 1,
                "user_id":333, "plan_id": 311, "unit_id": 311, "entity_id": 10002,
                "winfo_id": 311, "match_type": 0, "mining_type": 33},
            {"idea_id":444, "bid":32, "ad_type":188, "bid_type": 1,
                "user_id":444, "plan_id": 411, "unit_id": 411, "entity_id": 10003,
                "winfo_id": 311, "match_type": 0, "mining_type": 44},
            {"idea_id":555, "bid":33, "ad_type":188, "bid_type": 1,
                "user_id":555, "plan_id": 511, "unit_id": 511, "entity_id": 10004,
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
        
        flow_dict = EffectiveInteractionTimeDict()
        flow_dict.append(**{"id_tag": 4, "ad_id": 211, "flow": "1288_tu", \
                "miningtype": 0, "roiq_thr": 10, "pv_limit": 6, "effective_time": 20})
        self.t.feedas.setReloadFile(EffectiveInteractionTimeDict, flow_dict)

        effective_interaction_ctrq_whitelist = EffectiveInteractionCtrqWhitelist()
        effective_interaction_ctrq_whitelist.append(**{"entity_id": 10001, "userid": 222, "appsid": "*", \
                "tu": "*", "miningtype": 0})
        effective_interaction_ctrq_whitelist.append(**{"entity_id": 10002, "userid": 333, "appsid": "1288_appsid", \
                "tu": "1288_tu", "miningtype": 33})
        self.t.feedas.setReloadFile(EffectiveInteractionCtrqWhitelist, effective_interaction_ctrq_whitelist)

        ###### ctrq
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":222, "ctrq":11})
        idea_ctrq_dict.append(**{"idea_id":333, "ctrq":100})
        idea_ctrq_dict.append(**{"idea_id":444, "ctrq":100})
        idea_ctrq_dict.append(**{"idea_id":555, "ctrq":100})
        self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)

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

        ### 发送请求
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str_list  = ["[mockTime] max_mockcvrq_weight:[4.404819], mock_time_level:[1]"]
        for exp_str in exp_str_list:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

