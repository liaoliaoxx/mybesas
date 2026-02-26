#!/usr/bin/env python
# -*- coding: utf-8 -*-
"""
@author: zhaotao03
@copyright: Baidu Inc
@date: 2022.12
"""
from lib.feedasmodule.feedas_import import *
import time

class TestBesCompetBoost(FeedAsCase):
    """
    TestBesCompetBoost
    """

    OWNER = "zhaotao03"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = ['test_ee_fc_ratio', 'test_ee_fc_ratio_v3_bidding', 'test_ee_fc_ratio_v3_pd']
    day_of_year = time.strftime("%Y-%m-%d", time.localtime())

    def setUp(self):
        """公用配置等可在这里写"""
        redisdata = FeedAsRedisStubData(self.mp.m.env_num)
        self.day_of_year = time.strftime("%Y-%m-%d", time.localtime())
        pv_key = "idfa_test_123" + "_" + str(self.day_of_year)
        print pv_key
        redisdata.setIncrData(pv_key)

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

    def test_compet_boost1(self):
        """
        ABCS
        """

        # 基础流量配置
        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"refresh_count","value":"5"},' \
                '{"key":"app_sid", "value":"test_appsid"},' \
                '{"key":"A", "value":"3"},' \
                '{"key":"B", "value":"2000.123"},' \
                '{"key":"C", "value":"3"},' \
                '{"key":"S", "value":"1"},' \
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
            "DYNC_bes_compet_boost": "1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=dedup]." \
                "plugin_desc[plugin_name=dedup_proc].alive", 0)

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

        ### 竞败媒体词表
        compet_media_dict = CompetMediaDict()
        compet_media_dict.append(**{"cmatch":700, "app_sid":'1288_appsid', "tu":'1288_tu',
            "compet_dsp":3, "compet_type":3})
        self.t.feedas.setReloadFile(CompetMediaDict, compet_media_dict)
        ### 竞败客户词表
        compet_cust_dict = CompetCustDict()
        compet_cust_dict.append(**{"cust_id":333, "mining_type":33, "bid_top_thr_ratio":3.0, "roiq_thr":100})
        compet_cust_dict.append(**{"cust_id":444, "mining_type":44, "bid_top_thr_ratio":3.0, "roiq_thr":100})
        compet_cust_dict.append(**{"cust_id":555, "mining_type":55, "bid_top_thr_ratio":3.0, "roiq_thr":150})
        self.t.feedas.setReloadFile(CompetCustDict, compet_cust_dict)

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

        # media info
        exp_str = "hit compet_media_dict: cmatch[700], app_sid[1288_appsid], "\
                "tu[1288_tu], compet_dsp[3], compet_type[3]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # case 222
        exp_str = "simu_log->adv[222], compet_info_simu[2_1_0_0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # case 333
        exp_str = "hit compet_cust_dict: cust_id[333], minging_type[33], "\
                "bid_top_thr_ratio[3.00], roiq_thr[100], adv_roiq[2000]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ad_cpm: [600000], adv_bid: [10], adv_ctrq: [100000], adcpm_ratio: [0.60], " \
                "bid_top_thr_ratio: [3.00], compet_price: [2000]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "simu_log->adv[333], compet_info_simu[2_1_1_1_1_0_10_100000_600000_0.6000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # case 444
        exp_str = "hit compet_cust_dict: cust_id[444], minging_type[44], "\
                "bid_top_thr_ratio[3.00], roiq_thr[100], adv_roiq[2000]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ad_cpm: [1920000], adv_bid: [32], adv_ctrq: [100000], adcpm_ratio: [0.60], " \
                "bid_top_thr_ratio: [3.00], compet_price: [2000]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "simu_log->adv[444], compet_info_simu[2_1_1_1_1_1_32_100000_1920000_0.6000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # case 555
        exp_str = "hit compet_cust_dict: cust_id[555], minging_type[55], "\
                "bid_top_thr_ratio[3.00], roiq_thr[150], adv_roiq[2000]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ad_cpm: [1980000], adv_bid: [33], adv_ctrq: [100000], adcpm_ratio: [0.60], " \
                "bid_top_thr_ratio: [3.00], compet_price: [2000]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "simu_log->adv[555], compet_info_simu[2_1_1_1_1_1_33_100000_1980000_0.6000_1_34]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # final top bid
        exp_str = "Compet_adv_top1_bid: [34]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "compet_simu_log: compet_status[1], compet_price[2000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_compet_boost2(self):
        """
        B
        """

        # 基础流量配置
        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"refresh_count","value":"5"},' \
                '{"key":"app_sid", "value":"test_appsid"},' \
                '{"key":"A", "value":"65535"},' \
                '{"key":"B", "value":"2000.123"},' \
                '{"key":"C", "value":"65535"},' \
                '{"key":"S", "value":"65535"},' \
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
            "DYNC_bes_compet_boost": "1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=dedup]." \
                "plugin_desc[plugin_name=dedup_proc].alive", 0)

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

        ### 竞败媒体词表
        compet_media_dict = CompetMediaDict()
        compet_media_dict.append(**{"cmatch":700, "app_sid":'1288_appsid', "tu":'1288_tu',
            "compet_dsp":65535, "compet_type":65535})
        self.t.feedas.setReloadFile(CompetMediaDict, compet_media_dict)
        ### 竞败客户词表
        compet_cust_dict = CompetCustDict()
        compet_cust_dict.append(**{"cust_id":333, "mining_type":33, "bid_top_thr_ratio":3.0, "roiq_thr":100})
        compet_cust_dict.append(**{"cust_id":444, "mining_type":44, "bid_top_thr_ratio":3.0, "roiq_thr":100})
        compet_cust_dict.append(**{"cust_id":555, "mining_type":55, "bid_top_thr_ratio":3.0, "roiq_thr":150})
        self.t.feedas.setReloadFile(CompetCustDict, compet_cust_dict)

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

        # media info
        exp_str = "hit compet_media_dict: cmatch[700], app_sid[1288_appsid], "\
                "tu[1288_tu], compet_dsp[65535], compet_type[65535]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # case 222
        exp_str = "simu_log->adv[222], compet_info_simu[5_1_0_0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # case 333
        exp_str = "hit compet_cust_dict: cust_id[333], minging_type[33], "\
                "bid_top_thr_ratio[3.00], roiq_thr[100], adv_roiq[2000]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ad_cpm: [600000], adv_bid: [10], adv_ctrq: [100000], adcpm_ratio: [0.60], " \
                "bid_top_thr_ratio: [3.00], compet_price: [2000]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "simu_log->adv[333], compet_info_simu[5_1_1_1_1_0_10_100000_600000_0.6000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # case 444
        exp_str = "hit compet_cust_dict: cust_id[444], minging_type[44], "\
                "bid_top_thr_ratio[3.00], roiq_thr[100], adv_roiq[2000]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ad_cpm: [1920000], adv_bid: [32], adv_ctrq: [100000], adcpm_ratio: [0.60], " \
                "bid_top_thr_ratio: [3.00], compet_price: [2000]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "simu_log->adv[444], compet_info_simu[5_1_1_1_1_1_32_100000_1920000_0.6000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # case 555
        exp_str = "hit compet_cust_dict: cust_id[555], minging_type[55], "\
                "bid_top_thr_ratio[3.00], roiq_thr[150], adv_roiq[2000]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ad_cpm: [1980000], adv_bid: [33], adv_ctrq: [100000], adcpm_ratio: [0.60], " \
                "bid_top_thr_ratio: [3.00], compet_price: [2000]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "simu_log->adv[555], compet_info_simu[5_1_1_1_1_1_33_100000_1980000_0.6000_1_34]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


        # final top bid
        exp_str = "Compet_adv_top1_bid: [34]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "compet_simu_log: compet_status[1], compet_price[2000]"

    def test_compet_boost3(self):
        """
        ABCS_v2版
        """

        # 基础流量配置
        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"refresh_count","value":"5"},' \
                '{"key":"app_sid", "value":"test_appsid"},' \
                '{"key":"A", "value":"3"},' \
                '{"key":"B", "value":"2000.123"},' \
                '{"key":"C", "value":"3"},' \
                '{"key":"S", "value":"1"},' \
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
            "DYNC_bes_compet_boost": "1",
            "DYNC_bes_compet_boost_v2": "1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=dedup]." \
                "plugin_desc[plugin_name=dedup_proc].alive", 0)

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

        ### 竞败媒体词表
        compet_media_new_dict = CompetMediaNewDict()
        compet_media_new_dict.append(**{"cmatch":700, "app_sid":'1288_appsid', "tu":'1288_tu',
            "compet_dsp":3, "compet_type":3, "bid_top_thr_ratio":3.0, "compet_fc_ratio":0.6})
        self.t.feedas.setReloadFile(CompetMediaNewDict, compet_media_new_dict)
        ### 竞败客户词表
        compet_cust_new_dict = CompetCustNewDict()
        compet_cust_new_dict.append(**{"cust_id":333, "mining_type":33, "cmatch":700,
            "key_media":'1288_appsid', "roiq_thr":100})
        compet_cust_new_dict.append(**{"cust_id":444, "mining_type":44, "cmatch":700,
            "key_media":'1288_appsid', "roiq_thr":100})
        compet_cust_new_dict.append(**{"cust_id":555, "mining_type":55, "cmatch":700,
            "key_media":'1288_appsid', "roiq_thr":150})
        self.t.feedas.setReloadFile(CompetCustNewDict, compet_cust_new_dict)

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

        # media info
        exp_str = "hit compet_media_new_dict: cmatch[700], app_sid[1288_appsid], "\
                "compet_dsp[3], compet_type[3]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # case 222
        exp_str = "simu_log->adv[222], compet_info_simu[2_1_0_0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # case 333
        exp_str = "hit compet_cust_new_dict: cust_id[333], cmatch[700], "\
                "roiq_thr[100], adv_roiq[2000]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ad_cpm: [600000], adv_bid: [10], adv_ctrq: [100000], adcpm_ratio: [0.60], " \
                "bid_top_thr_ratio: [3.00], compet_price: [2000]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "simu_log->adv[333], compet_info_simu[2_1_1_1_1_0_10_100000_600000_0.6000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # case 444
        exp_str = "hit compet_cust_new_dict: cust_id[444], cmatch[700], "\
                "roiq_thr[100], adv_roiq[2000]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ad_cpm: [1920000], adv_bid: [32], adv_ctrq: [100000], adcpm_ratio: [0.60], " \
                "bid_top_thr_ratio: [3.00], compet_price: [2000]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "simu_log->adv[444], compet_info_simu[2_1_1_1_1_1_32_100000_1920000_0.6000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # case 555
        exp_str = "hit compet_cust_new_dict: cust_id[555], cmatch[700], "\
                "roiq_thr[150], adv_roiq[2000]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ad_cpm: [1980000], adv_bid: [33], adv_ctrq: [100000], adcpm_ratio: [0.60], " \
                "bid_top_thr_ratio: [3.00], compet_price: [2000]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "simu_log->adv[555], compet_info_simu[2_1_1_1_1_1_33_100000_1980000_0.6000_1_56]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # final top bid
        exp_str = "Compet_adv_top1_bid: [56]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "compet_simu_log: compet_status[1], compet_price[2000], " \
                "compet_boost_v1[0], compet_fc_ratio[0.60]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_compet_boost4(self):
        """
        ABCS_v2版 + shuaci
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
            "DYNC_bes_compet_boost_shuaci":"1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=dedup]." \
                "plugin_desc[plugin_name=dedup_proc].alive", 0)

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

        # media info
        exp_str = "hit compet_media_new_dict_v2: cmatch[700], app_sid[1288_appsid], "\
                "compet_dsp[3], compet_type[3]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # case 222
        exp_str = "simu_log->adv[222], compet_info_simu[2_1_0_0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # case 333
        exp_str = "hit compet_cust_new_dict: cust_id[333], cmatch[700], "\
                "roiq_thr[100], adv_roiq[2000]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ad_cpm: [600000], adv_bid: [10], adv_ctrq: [100000], adcpm_ratio: [0.60], " \
                "bid_top_thr_ratio: [3.00], compet_price: [2000]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "simu_log->adv[333], compet_info_simu[2_1_1_1_1_0_10_100000_600000_0.6000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # case 444
        exp_str = "hit compet_cust_new_dict: cust_id[444], cmatch[700], "\
                "roiq_thr[100], adv_roiq[2000]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ad_cpm: [1920000], adv_bid: [32], adv_ctrq: [100000], adcpm_ratio: [0.60], " \
                "bid_top_thr_ratio: [3.00], compet_price: [2000]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "simu_log->adv[444], compet_info_simu[2_1_1_1_1_1_32_100000_1920000_0.6000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # case 555
        exp_str = "hit compet_cust_new_dict: cust_id[555], cmatch[700], "\
                "roiq_thr[150], adv_roiq[2000]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ad_cpm: [1980000], adv_bid: [33], adv_ctrq: [100000], adcpm_ratio: [0.60], " \
                "bid_top_thr_ratio: [3.00], compet_price: [2000]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "simu_log->adv[555], compet_info_simu[2_1_1_1_1_1_33_100000_1980000_0.6000_1_56]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # final top bid
        exp_str = "Compet_adv_top1_bid: [56]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "compet_simu_log: compet_status[1], compet_price[2000], " \
                "compet_boost_v1[0], compet_fc_ratio[0.60]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_compet_boost5(self):
        """
        ABCS_v2版 + shuaci + mining_type branch + compet_price branch
        """

        # 基础流量配置
        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"device_id","value":"idfa_test_123"},' \
                '{"key":"refresh_count","value":"5"},' \
                '{"key":"ori_fc_ratio","value":"0.60"},' \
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
            "DYNC_bes_compet_boost_shuaci":"1",
            "DYNC_enable_mt_comp_level_into_afdbes":"1",
            "DYNC_bes_bidding_ee_v1":"1",
            "DYNC_bes_bidding_ee_v2":"1",
            "DYNC_bes_bidding_ee_v1_test":"1",
            "DYNC_enable_mining_type_branch":"1",
            "DYNC_enable_compet_price":"1",
            "DYNC_enable_feed_ad_entity_tag_asp":"1",
            "DYNC_bes_compet_boost_shuaci_transfer":"1",
            "DYNC_bes_compet_boost_v3":"1",
            "DYNC_enable_compet_winserver":"1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]."\
                "plugin_desc[plugin_name=set_tu_userid_q_bucket].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.fc_support_truncate_num", 10)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.ee_fc_ratio_min", 0.4)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.ee_fc_ratio_max", 2.0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.fc_max_adcpm", 1000000000)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=dedup]." \
                "plugin_desc[plugin_name=dedup_proc].alive", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_winq_extract].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_winq_support].alive", 1)
        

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

        ### 高精准分支拆分词表
        bes_mining_type_branch_dict = BesMiningTypeBranchDict()
        bes_mining_type_branch_dict.append(**{"mining_type":22, "trigger_level": 2})
        bes_mining_type_branch_dict.append(**{"mining_type":33, "trigger_level": 3})
        self.t.feedas.setReloadFile(BesMiningTypeBranchDict, bes_mining_type_branch_dict)

        ### 竞败价格分档标记词表
        bes_compet_price_dict = BesCompetPriceDict()
        bes_compet_price_dict.append(**{"cmatch":700, "app_sid": '1288_appsid', "tu": '1288_tu',
                "compet_dsp": 3, "user_id": 333, "compet_level_info": "[\t0\t10\t1\t1.2\t0\t]"})
        bes_compet_price_dict.append(**{"cmatch":700, "app_sid": '1288_appsid', "tu": '1288_tu',
                "compet_dsp": 3, "user_id": 444, "compet_level_info": "[\t0\t10\t1\t1.2\t0\t15\t25\t2\t1.5\t0\t]"})
        bes_compet_price_dict.append(**{"cmatch":700, "app_sid": '1288_appsid', "tu": '1288_tu',
                "compet_dsp": 3, "user_id": 555, "compet_level_info": "[\t10\t20\t1\t1.4\t0\t30\t50\t2\t1.5\t0\t]"})
        self.t.feedas.setReloadFile(BesCompetPriceDict, bes_compet_price_dict)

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

        
        bes_winq_support_dict = BesWinqSupportDict()
        bes_winq_support_dict.append(**{"dim": 4, "adv_key":"*", "media_key": "1288_tu", 
            "boost_winq_info":"[\t1\t150000000\t1.1\t1.2\t10\t]"})
        bes_winq_support_dict.append(**{"dim": 5, "adv_key":"*", "media_key": "1288_appsid", 
            "boost_winq_info":"[\t1\t150000000\t1.1\t1.2\t10\t]"})
        bes_winq_support_dict.append(**{"dim": 6, "adv_key":"*", "media_key": "700", 
            "boost_winq_info":"[\t1\t150000000\t1.1\t1.2\t10\t]"})
        self.t.feedas.setReloadFile(BesWinqSupportDict, bes_winq_support_dict)

        ### roiq分桶
        tu_userid_roiq_bucket_dict = TuUseridRoiqBucketDict()
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288_tu", "user_id":222, \
            "tu_userid_roiq_bucket":"[\t100\t1\t2000\t2\t30000\t3\t400000\t4\t1000000\t5\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288_tu", "user_id":333, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288_appsid", "user_id":555, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        self.t.feedas.setReloadFile(TuUseridRoiqBucketDict, tu_userid_roiq_bucket_dict)

        ### fc_ratio词表
        bes_fc_ratio_dict = BesFcRatioDict()
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288_tu", "user_id":222, "shuaci_level":1,\
            "roiq_bucket":2, "compet_effect": 0, "ee_ratio": 1.2})
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288_tu", "user_id":333, "shuaci_level":-10,\
            "roiq_bucket":3, "compet_effect": 0, "ee_ratio": 1.3})
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288_tu", "user_id":555, "shuaci_level":-10,\
            "roiq_bucket":-10, "compet_effect": 1, "ee_ratio": 1.5})
        self.t.feedas.setReloadFile(BesFcRatioDict, bes_fc_ratio_dict)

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

        # mining type branch
        exp_str = "adv[222] mining_type[22], trigger_level[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[333] mining_type[33], trigger_level[3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[555] mining_type[55], trigger_level[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # compet price branch
        exp_str = "adv[222] not hit compet price dict" 
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[333] compet_left_bound[0], compet_right_bound[10], compet_level[0], max_compet_ratio[1.00]" 
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[444] compet_left_bound[15], compet_right_bound[25], compet_level[2], max_compet_ratio[1.50]" 
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[555] compet_left_bound[10], compet_right_bound[20], compet_level[1], max_compet_ratio[1.40]" 
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # rioq bucket
        exp_str = "flow result cmatch[700] app_sid[1288_appsid] tu[1288_tu]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "adv[222] roiq[2000], roiq_bucket[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[333] roiq[2000], roiq_bucket[3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[555] roiq[2000], roiq_bucket[3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # case 222
        exp_str = "simu_log->adv[222], compet_info_simu[2_0_0_0_0_0_1.00_0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # case 333
        exp_str = "simu_log->adv[333], compet_info_simu[2_1_1_0_10_0_1.00_0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # case 444
        exp_str = "simu_log->adv[444], compet_info_simu[2_1_1_15_25_2_1.50_1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # case 555
        exp_str = "simu_log->adv[555], compet_info_simu[2_1_1_10_20_1_1.40_1_33_100000_1980000_0.6000_1_46]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


        # bes_compet_boost_v3
        exp_str = "Compet_adv_top1_bid before compet_bid_ratio: [33]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "Compet_adv_top1_bid: [46], compet_bid_ratio: [1.40]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_ee_fc_ratio(self):
        """
        ee_fc_ratio
        """

        # 基础流量配置
        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"device_id","value":"idfa_test_123"},' \
                '{"key":"refresh_count","value":"5"},' \
                '{"key":"ori_fc_ratio","value":"0.60"},' \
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
            "DYNC_bes_compet_boost_shuaci":"1",
            "DYNC_enable_mt_comp_level_into_afdbes":"1",
            "DYNC_bes_bidding_ee_v1":"1",
            "DYNC_bes_bidding_ee_v2":"1",
            "DYNC_bes_bidding_ee_v1_test":"1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]."\
                "plugin_desc[plugin_name=set_tu_userid_q_bucket].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.fc_support_truncate_num", 10)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.ee_fc_ratio_min", 0.4)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.ee_fc_ratio_max", 2.0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.fc_max_adcpm", 1000000000)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=dedup]." \
                "plugin_desc[plugin_name=dedup_proc].alive", 0)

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

        ### roiq分桶
        tu_userid_roiq_bucket_dict = TuUseridRoiqBucketDict()
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288_tu", "user_id":222, \
            "tu_userid_roiq_bucket":"[\t100\t1\t2000\t2\t30000\t3\t400000\t4\t1000000\t5\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288_tu", "user_id":333, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288_appsid", "user_id":555, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        self.t.feedas.setReloadFile(TuUseridRoiqBucketDict, tu_userid_roiq_bucket_dict)

        ### fc_ratio词表
        bes_fc_ratio_dict = BesFcRatioDict()
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288_tu", "user_id":222, "shuaci_level":1,\
            "roiq_bucket":2, "compet_effect": 0, "ee_ratio": 1.2})
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288_tu", "user_id":333, "shuaci_level":-10,\
            "roiq_bucket":3, "compet_effect": 0, "ee_ratio": 1.3})
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288_tu", "user_id":555, "shuaci_level":-10,\
            "roiq_bucket":-10, "compet_effect": 1, "ee_ratio": 1.5})
        self.t.feedas.setReloadFile(BesFcRatioDict, bes_fc_ratio_dict)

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

        # media info
        exp_str = "hit compet_media_new_dict_v2: cmatch[700], app_sid[1288_appsid], "\
                "compet_dsp[3], compet_type[3]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # rioq bucket
        exp_str = "flow result cmatch[700] app_sid[1288_appsid] tu[1288_tu]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "adv[222] roiq[2000], roiq_bucket[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[333] roiq[2000], roiq_bucket[3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[555] roiq[2000], roiq_bucket[3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # case 222
        exp_str = "hit bes_fc_ratio_dict: adv[222] tu[1288_tu] shuaci_level[1], roiq_bucket[2] "\
                "compet_effect[0], ee_ratio[1.20] ee_fc_label[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "before limit cur adv[222], bid_type[1], ee_fc_label[1] ee_ratio[1.200000] ee_fc_ratio[0.720000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "after limit cur adv[222], bid_type[1], ee_fc_label[1] ee_ratio[1.200000] ee_fc_ratio[0.720000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "cur adv[222], bid_type[1], ee_fc_label[1] ee_ratio[1.200000] ee_fc_ratio[0.720000], "\
                "ad_cpm[1920000] ee_fc_adcpm[1382400]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # case 555
        exp_str = "hit bes_fc_ratio_dict: adv[555] tu[1288_tu] shuaci_level[1], roiq_bucket[3] "\
                "compet_effect[1], ee_ratio[1.50] ee_fc_label[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "before limit cur adv[555], bid_type[1], ee_fc_label[1] ee_ratio[1.500000] ee_fc_ratio[0.900000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "after limit cur adv[555], bid_type[1], ee_fc_label[1] ee_ratio[1.500000] ee_fc_ratio[0.900000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "cur adv[555], bid_type[1], ee_fc_label[1] ee_ratio[1.500000] ee_fc_ratio[0.900000], "\
                "ad_cpm[1920000] ee_fc_adcpm[1728000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # final top bid
        exp_str = "Compet_adv_top1_bid: [56]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "compet_simu_log: compet_status[1], compet_price[2000], " \
                "compet_boost_v1[0], compet_fc_ratio[0.60]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_ee_fc_ratio_v3_bidding(self):
        """
        ee_fc_ratio_v3_bidding
        """

        # 基础流量配置
        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"device_id","value":"idfa_test_123"},' \
                '{"key":"refresh_count","value":"5"},' \
                '{"key":"ori_fc_ratio","value":"0.60"},' \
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
            "DYNC_bes_compet_boost_shuaci":"1",
            "DYNC_enable_mt_comp_level_into_afdbes":"1",
            "DYNC_bes_bidding_ee_v1":"1",
            "DYNC_bes_bidding_ee_v2":"1",
            "DYNC_bes_bidding_ee_v1_test":"1",
            "DYNC_bes_bidding_ee_v3":"1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]."\
                "plugin_desc[plugin_name=set_tu_userid_q_bucket].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.fc_support_truncate_num", 10)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.ee_fc_ratio_min", 0.4)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.ee_fc_ratio_max", 2.0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.fc_max_adcpm", 1000000000)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=dedup]." \
                "plugin_desc[plugin_name=dedup_proc].alive", 0)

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

        ### roiq分桶
        tu_userid_roiq_bucket_dict = TuUseridRoiqBucketDict()
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288_tu", "user_id":222, \
            "tu_userid_roiq_bucket":"[\t100\t1\t2000\t2\t30000\t3\t400000\t4\t1000000\t5\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288_tu", "user_id":333, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288_appsid", "user_id":555, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        self.t.feedas.setReloadFile(TuUseridRoiqBucketDict, tu_userid_roiq_bucket_dict)

        ### fc_ratio词表
        bes_fc_ratio_dict = BesFcRatioDict()
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288_tu", "user_id":222, "shuaci_level":1,\
            "roiq_bucket":2, "compet_effect": 0, "ee_ratio": 1.2})
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288_tu", "user_id":333, "shuaci_level":-10,\
            "roiq_bucket":3, "compet_effect": 0, "ee_ratio": 1.3})
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288_tu", "user_id":555, "shuaci_level":-10,\
            "roiq_bucket":-10, "compet_effect": 1, "ee_ratio": 1.5})
        self.t.feedas.setReloadFile(BesFcRatioDict, bes_fc_ratio_dict)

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

        # media info
        exp_str = "hit compet_media_new_dict_v2: cmatch[700], app_sid[1288_appsid], "\
                "compet_dsp[3], compet_type[3]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # check the pd/bidding
        exp_str = "ori_fc_ratio[0.600000] or adcpm_flow_type[0] are ok"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # rioq bucket
        exp_str = "flow result cmatch[700] app_sid[1288_appsid] tu[1288_tu]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "adv[222] roiq[2000], roiq_bucket[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[333] roiq[2000], roiq_bucket[3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[555] roiq[2000], roiq_bucket[3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # case 222
        exp_str = "hit bes_fc_ratio_dict: adv[222] tu[1288_tu] shuaci_level[1], roiq_bucket[2] "\
                "compet_effect[0], ee_ratio[1.20] ee_fc_label[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "before limit cur bes_flow[0], adv[222], bid_type[1], ee_fc_label[1] ee_ratio[1.200000] "\
                "ee_fc_ratio[0.720000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "after limit cur bes_flow[0], adv[222], bid_type[1], ee_fc_label[1] ee_ratio[1.200000] "\
                "ee_fc_ratio[0.720000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "cur bes_flow[0], adv[222], bid_type[1], ee_fc_label[1] ee_ratio[1.200000] ee_fc_ratio[0.720000], "\
                "ad_cpm[1920000] ee_fc_adcpm[1382400]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes_proctect_ad_cpm: not filtered, ad_cpm[1920000] is greater than ad_min_cpm[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


        # case 555
        exp_str = "hit bes_fc_ratio_dict: adv[555] tu[1288_tu] shuaci_level[1], roiq_bucket[3] "\
                "compet_effect[1], ee_ratio[1.50] ee_fc_label[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "before limit cur bes_flow[0], adv[555], bid_type[1], ee_fc_label[1] ee_ratio[1.500000] "\
                "ee_fc_ratio[0.900000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "after limit cur bes_flow[0], adv[555], bid_type[1], ee_fc_label[1] ee_ratio[1.500000] "\
                "ee_fc_ratio[0.900000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "cur bes_flow[0], adv[555], bid_type[1], ee_fc_label[1] ee_ratio[1.500000] ee_fc_ratio[0.900000], "\
                "ad_cpm[1920000] ee_fc_adcpm[1728000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # final top bid
        exp_str = "Compet_adv_top1_bid: [56]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "compet_simu_log: compet_status[1], compet_price[2000], " \
                "compet_boost_v1[0], compet_fc_ratio[0.60]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def test_ee_fc_ratio_v3_pd(self):
        """
        ee_fc_ratio_v3_pd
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
            "DYNC_bes_compet_boost_shuaci":"1",
            "DYNC_enable_mt_comp_level_into_afdbes":"1",
            "DYNC_bes_bidding_ee_v1":"1",
            "DYNC_bes_bidding_ee_v2":"1",
            "DYNC_bes_bidding_ee_v1_test":"1",
            "DYNC_bes_bidding_ee_v3":"1",
            "DYNC_bes_adv_adcpm_ratio_switch":"1",
            "DYNC_enable_adcpm_flow_type":"1",
            "DYNC_enable_bes_tu_type_asp_log":"1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]."\
                "plugin_desc[plugin_name=set_tu_userid_q_bucket].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.fc_support_truncate_num", 10)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.ee_fc_ratio_min", 0.4)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.ee_fc_ratio_max", 2.0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.fc_max_adcpm", 1000000000)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=dedup]." \
                "plugin_desc[plugin_name=dedup_proc].alive", 0)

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

        ### pd词表
        bes_tu_to_min_cpm_dict = BesTuToMinCpmDict()
        bes_tu_to_min_cpm_dict.append(**{"tu": "1288_tu", "min_cpm":"0"})
        self.t.feedas.setReloadFile(BesTuToMinCpmDict, bes_tu_to_min_cpm_dict)

        ### roiq分桶
        tu_userid_roiq_bucket_dict = TuUseridRoiqBucketDict()
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288_tu", "user_id":222, \
            "tu_userid_roiq_bucket":"[\t100\t1\t2000\t2\t30000\t3\t400000\t4\t1000000\t5\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288_tu", "user_id":333, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288_appsid", "user_id":555, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        self.t.feedas.setReloadFile(TuUseridRoiqBucketDict, tu_userid_roiq_bucket_dict)

        ### fc_ratio词表
        bes_fc_ratio_dict = BesFcRatioDict()
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288_tu", "user_id":222, "shuaci_level":1,\
            "roiq_bucket":2, "compet_effect": 0, "ee_ratio": 1.2})
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288_tu", "user_id":333, "shuaci_level":-10,\
            "roiq_bucket":3, "compet_effect": 0, "ee_ratio": 1.3})
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288_tu", "user_id":555, "shuaci_level":-10,\
            "roiq_bucket":-10, "compet_effect": 1, "ee_ratio": 1.5})
        self.t.feedas.setReloadFile(BesFcRatioDict, bes_fc_ratio_dict)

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

        # media info
        exp_str = "hit compet_media_new_dict_v2: cmatch[700], app_sid[1288_appsid], "\
                "compet_dsp[3], compet_type[3]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # check the pd/bidding
        exp_str = "ori_fc_ratio[0.000000] or adcpm_flow_type[3] are ok"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # rioq bucket
        exp_str = "flow result cmatch[700] app_sid[1288_appsid] tu[1288_tu]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "adv[222] roiq[2000], roiq_bucket[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[333] roiq[2000], roiq_bucket[3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[555] roiq[2000], roiq_bucket[3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # case 222
        exp_str = "hit bes_fc_ratio_dict: adv[222] tu[1288_tu] shuaci_level[1], roiq_bucket[2] "\
                "compet_effect[0], ee_ratio[1.20] ee_fc_label[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "before limit cur bes_flow[3], adv[222], bid_type[1], ee_fc_label[1] ee_ratio[1.200000] "\
                "ee_fc_ratio[0.720000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "after limit cur bes_flow[3], adv[222], bid_type[1], ee_fc_label[1] ee_ratio[1.200000] "\
                "ee_fc_ratio[0.720000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "cur bes_flow[3], adv[222], bid_type[1], ee_fc_label[1] ee_ratio[1.200000] ee_fc_ratio[0.720000], "\
                "ad_cpm[1920000] ee_fc_adcpm[1382400]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes_proctect_ad_cpm: not filtered, ad_cpm[1920000] is greater than ad_min_cpm[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


        # case 555
        exp_str = "hit bes_fc_ratio_dict: adv[555] tu[1288_tu] shuaci_level[1], roiq_bucket[3] "\
                "compet_effect[1], ee_ratio[1.50] ee_fc_label[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "before limit cur bes_flow[3], adv[555], bid_type[1], ee_fc_label[1] ee_ratio[1.500000] "\
                "ee_fc_ratio[0.900000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "after limit cur bes_flow[3], adv[555], bid_type[1], ee_fc_label[1] ee_ratio[1.500000] "\
                "ee_fc_ratio[0.900000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "cur bes_flow[3], adv[555], bid_type[1], ee_fc_label[1] ee_ratio[1.500000] ee_fc_ratio[0.900000], "\
                "ad_cpm[1920000] ee_fc_adcpm[1728000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # final top bid
        exp_str = "Compet_adv_top1_bid: [56]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "compet_simu_log: compet_status[1], compet_price[2000], " \
                "compet_boost_v1[0], compet_fc_ratio[0.60]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))



    def test_weak_boost(self):
        """
        boost_type = 64
        再营销精排弱扶持
        """

        # 基础流量配置
        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"device_id","value":"idfa_test_123"},' \
                '{"key":"refresh_count","value":"5"},' \
                '{"key":"ori_fc_ratio","value":"0.60"},' \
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
            "DYNC_bes_compet_boost_shuaci":"1",
            "DYNC_enable_mt_comp_level_into_afdbes":"1",
            "DYNC_bes_bidding_ee_v1":"1",
            "DYNC_bes_bidding_ee_v2":"1",
            "DYNC_bes_bidding_ee_v1_test":"1",
            "DYNC_enable_mining_type_branch":"1",
            "DYNC_enable_compet_price":"1",
            "DYNC_enable_feed_ad_entity_tag_asp":"1",
            "DYNC_bes_compet_boost_shuaci_transfer":"1",
            "DYNC_bes_compet_boost_v3":"1",
            "DYNC_bes_boost_weak_move":"1",
            "DYNC_enable_bes_weak_boost":"1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]."\
                "plugin_desc[plugin_name=set_tu_userid_q_bucket].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.fc_support_truncate_num", 10)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.ee_fc_ratio_min", 0.4)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.ee_fc_ratio_max", 2.0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.fc_max_adcpm", 1000000000)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=dedup]." \
                "plugin_desc[plugin_name=dedup_proc].alive", 0)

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

        ### 再营销精排弱扶持词表
        weak_support_bid_ratio_dict = WeakSupportBidRatioDict()
        weak_support_bid_ratio_dict.append(**{"mining_type":22, "user_id":222, "bid_ratio":1.1})
        weak_support_bid_ratio_dict.append(**{"mining_type":33, "user_id":333, "bid_ratio":1.1})
        self.t.feedas.setReloadFile(WeakSupportBidRatioDict, weak_support_bid_ratio_dict)

        
        ### 刷次映射档位词表
        bes_compet_shuaci_dict = BesCompetShuaciDict()
        bes_compet_shuaci_dict.append(**{"cmatch":700, "app_sid":'1288_appsid', "tu":'1288_tu',
            "bes_compet_shuaci_bucket":"[\t10\t1\t20\t2\t30\t3\t]"})
        self.t.feedas.setReloadFile(BesCompetShuaciDict, bes_compet_shuaci_dict)

        ### 高精准分支拆分词表
        bes_mining_type_branch_dict = BesMiningTypeBranchDict()
        bes_mining_type_branch_dict.append(**{"mining_type":22, "trigger_level": 2})
        bes_mining_type_branch_dict.append(**{"mining_type":33, "trigger_level": 3})
        self.t.feedas.setReloadFile(BesMiningTypeBranchDict, bes_mining_type_branch_dict)

        ### 竞败价格分档标记词表
        bes_compet_price_dict = BesCompetPriceDict()
        bes_compet_price_dict.append(**{"cmatch":700, "app_sid": '1288_appsid', "tu": '1288_tu',
                "compet_dsp": 3, "user_id": 333, "compet_level_info": "[\t0\t10\t1\t1.2\t0\t]"})
        bes_compet_price_dict.append(**{"cmatch":700, "app_sid": '1288_appsid', "tu": '1288_tu',
                "compet_dsp": 3, "user_id": 444, "compet_level_info": "[\t0\t10\t1\t1.2\t0\t15\t25\t2\t1.5\t0\t]"})
        bes_compet_price_dict.append(**{"cmatch":700, "app_sid": '1288_appsid', "tu": '1288_tu',
                "compet_dsp": 3, "user_id": 555, "compet_level_info": "[\t10\t20\t1\t1.4\t0\t30\t50\t2\t1.5\t0\t]"})
        self.t.feedas.setReloadFile(BesCompetPriceDict, bes_compet_price_dict)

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

        ### roiq分桶
        tu_userid_roiq_bucket_dict = TuUseridRoiqBucketDict()
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288_tu", "user_id":222, \
            "tu_userid_roiq_bucket":"[\t100\t1\t2000\t2\t30000\t3\t400000\t4\t1000000\t5\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288_tu", "user_id":333, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288_appsid", "user_id":555, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        self.t.feedas.setReloadFile(TuUseridRoiqBucketDict, tu_userid_roiq_bucket_dict)

        ### fc_ratio词表
        bes_fc_ratio_dict = BesFcRatioDict()
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288_tu", "user_id":222, "shuaci_level":1,\
            "roiq_bucket":2, "compet_effect": 0, "ee_ratio": 1.2})
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288_tu", "user_id":333, "shuaci_level":-10,\
            "roiq_bucket":3, "compet_effect": 0, "ee_ratio": 1.3})
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288_tu", "user_id":555, "shuaci_level":-10,\
            "roiq_bucket":-10, "compet_effect": 1, "ee_ratio": 1.5})
        self.t.feedas.setReloadFile(BesFcRatioDict, bes_fc_ratio_dict)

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

        
        # 再营销精排弱扶持 读取词表
        exp_str = "[bes_boost_set_status_new] bes_weak_support_bid_ratio_dict: adv[222] hit WeakSupportBidRatioDict, "\
                "_bes_pv_need_cpm_support[0] is_need_cpm_support[0]is_bes_boost_adv[1] bes_boost_type[64] bes_support_type[64], "\
                "bes_boost_bid_ratio_vector->[1.10]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_boost_set_status_new] bes_weak_support_bid_ratio_dict: adv[333] hit WeakSupportBidRatioDict, "\
                "_bes_pv_need_cpm_support[0] is_need_cpm_support[0]is_bes_boost_adv[1] bes_boost_type[64] bes_support_type[64], "\
                "bes_boost_bid_ratio_vector->[1.10]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_boost_set_status_new] bes_weak_support_bid_ratio_dict: adv[444] not nit WeakSupportBidRatioDict"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_boost_set_status_new] bes_weak_support_bid_ratio_dict: adv[555] not nit WeakSupportBidRatioDict"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # 溢价生效
        exp_str = "[bes_boost_bid_support] bes_boost_bid_ratio init[1.00]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[bes_boost_bid_support] bes_boost_bid_ratio with bes_weak_boost[1.10]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


        exp_str = "[bes_boost_bid_support] enable_bes_weak_boost before: adv[222], bes_boost_type[64], "\
                "bes_boost_bid_delta[0], adv->bid_ratio[0.96], adv->bid[32]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_boost_bid_support] enable_bes_weak_boost after: adv[222], bes_boost_type[64], "\
                "bes_boost_bid_delta[0], adv->bid_ratio[0.96], adv->bid[35]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_boost_bid_support] enable_bes_weak_boost before: adv[333], bes_boost_type[1088], "\
                "bes_boost_bid_delta[0], adv->bid_ratio[0.96], adv->bid[10]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_boost_bid_support] enable_bes_weak_boost after: adv[333], bes_boost_type[1088], "\
                "bes_boost_bid_delta[0], adv->bid_ratio[0.96], adv->bid[11]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        
        # bid调整
        exp_str = "[bes_boost_bid_support] adv idea_id[222] adjust bid, is_bes_boost_adv[1] bes_support_type[64] "\
                "bes_boost_type[64] before_bid[32]->bid[35] sort_cpm[350000.0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_boost_bid_support] adv idea_id[333] adjust bid, is_bes_boost_adv[1] bes_support_type[1088] "\
                "bes_boost_type[1088] before_bid[10]->bid[11] sort_cpm[110000.0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_boost_bid_support] adv idea_id[444] adjust bid, is_bes_boost_adv[1] bes_support_type[1024] "\
                "bes_boost_type[1024] before_bid[32]->bid[32] sort_cpm[320000.0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_boost_bid_support] adv idea_id[555] adjust bid, is_bes_boost_adv[1] bes_support_type[1024] "\
                "bes_boost_type[1024] before_bid[33]->bid[33] sort_cpm[330000.0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def test_weak_delta_boost(self):
        """
        boost_type = 64
        再营销精排弱扶持
        """

        # 基础流量配置
        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"device_id","value":"idfa_test_123"},' \
                '{"key":"refresh_count","value":"5"},' \
                '{"key":"ori_fc_ratio","value":"0.60"},' \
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
            "DYNC_bes_compet_boost_shuaci":"1",
            "DYNC_enable_mt_comp_level_into_afdbes":"1",
            "DYNC_bes_bidding_ee_v1":"1",
            "DYNC_bes_bidding_ee_v2":"1",
            "DYNC_bes_bidding_ee_v1_test":"1",
            "DYNC_enable_mining_type_branch":"1",
            "DYNC_enable_compet_price":"1",
            "DYNC_enable_feed_ad_entity_tag_asp":"1",
            "DYNC_bes_compet_boost_shuaci_transfer":"1",
            "DYNC_bes_compet_boost_v3":"1",
            "DYNC_bes_boost_weak_move":"1",
            "DYNC_enable_bes_weak_boost":"1",
            "DYNC_bes_remarket_week_biddelta":"1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]."\
                "plugin_desc[plugin_name=set_tu_userid_q_bucket].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.fc_support_truncate_num", 10)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.ee_fc_ratio_min", 0.4)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.ee_fc_ratio_max", 2.0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.fc_max_adcpm", 1000000000)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=dedup]." \
                "plugin_desc[plugin_name=dedup_proc].alive", 0)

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

        ### 再营销精排弱扶持词表
        weak_support_bid_ratio_dict = WeakSupportBidDeltaDict()
        weak_support_bid_ratio_dict.append(**{"mining_type":22, "user_id":222, "bid_ratio":1.1, \
                "bid_delta": 1200})
        weak_support_bid_ratio_dict.append(**{"mining_type":33, "user_id":333, "bid_ratio":1.1, \
                "bid_delta": 2200})
        self.t.feedas.setReloadFile(WeakSupportBidDeltaDict, weak_support_bid_ratio_dict)

        
        ### 刷次映射档位词表
        bes_compet_shuaci_dict = BesCompetShuaciDict()
        bes_compet_shuaci_dict.append(**{"cmatch":700, "app_sid":'1288_appsid', "tu":'1288_tu',
            "bes_compet_shuaci_bucket":"[\t10\t1\t20\t2\t30\t3\t]"})
        self.t.feedas.setReloadFile(BesCompetShuaciDict, bes_compet_shuaci_dict)

        ### 高精准分支拆分词表
        bes_mining_type_branch_dict = BesMiningTypeBranchDict()
        bes_mining_type_branch_dict.append(**{"mining_type":22, "trigger_level": 2})
        bes_mining_type_branch_dict.append(**{"mining_type":33, "trigger_level": 3})
        self.t.feedas.setReloadFile(BesMiningTypeBranchDict, bes_mining_type_branch_dict)

        ### 竞败价格分档标记词表
        bes_compet_price_dict = BesCompetPriceDict()
        bes_compet_price_dict.append(**{"cmatch":700, "app_sid": '1288_appsid', "tu": '1288_tu',
                "compet_dsp": 3, "user_id": 333, "compet_level_info": "[\t0\t10\t1\t1.2\t0\t]"})
        bes_compet_price_dict.append(**{"cmatch":700, "app_sid": '1288_appsid', "tu": '1288_tu',
                "compet_dsp": 3, "user_id": 444, "compet_level_info": "[\t0\t10\t1\t1.2\t0\t15\t25\t2\t1.5\t0\t]"})
        bes_compet_price_dict.append(**{"cmatch":700, "app_sid": '1288_appsid', "tu": '1288_tu',
                "compet_dsp": 3, "user_id": 555, "compet_level_info": "[\t10\t20\t1\t1.4\t0\t30\t50\t2\t1.5\t0\t]"})
        self.t.feedas.setReloadFile(BesCompetPriceDict, bes_compet_price_dict)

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

        ### roiq分桶
        tu_userid_roiq_bucket_dict = TuUseridRoiqBucketDict()
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288_tu", "user_id":222, \
            "tu_userid_roiq_bucket":"[\t100\t1\t2000\t2\t30000\t3\t400000\t4\t1000000\t5\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288_tu", "user_id":333, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288_appsid", "user_id":555, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        self.t.feedas.setReloadFile(TuUseridRoiqBucketDict, tu_userid_roiq_bucket_dict)

        ### fc_ratio词表
        bes_fc_ratio_dict = BesFcRatioDict()
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288_tu", "user_id":222, "shuaci_level":1,\
            "roiq_bucket":2, "compet_effect": 0, "ee_ratio": 1.2})
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288_tu", "user_id":333, "shuaci_level":-10,\
            "roiq_bucket":3, "compet_effect": 0, "ee_ratio": 1.3})
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288_tu", "user_id":555, "shuaci_level":-10,\
            "roiq_bucket":-10, "compet_effect": 1, "ee_ratio": 1.5})
        self.t.feedas.setReloadFile(BesFcRatioDict, bes_fc_ratio_dict)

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

        
        # 再营销精排弱扶持 读取词表
        exp_str = "[bes_boost_set_status_new] hit weak_support_bid_delta_dict: user[222] mining_type[22] "\
                "and got biddelta[1200] and bidratio[1.100000] for supportid[6], is_bes_boost_adv[1] "\
                "bes_boost_type[64] bes_support_type[64], "\
                "bes_boost_bid_ratio_vector->[1.100000] bes_boost_bid_delta_vector->[1200]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "[bes_boost_set_status_new] hit weak_support_bid_delta_dict: user[333] mining_type[33] "\
                "and got biddelta[2200] and bidratio[1.100000] for supportid[6], is_bes_boost_adv[1] "\
                "bes_boost_type[64] bes_support_type[64], "\
                "bes_boost_bid_ratio_vector->[1.100000] bes_boost_bid_delta_vector->[2200]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_boost_set_status_new] miss weak_support_bid_delta_dict: user[444] mining_type[44]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # 溢价生效
        exp_str = "[bes_boost_bid_support] bes_boost_bid_ratio with bes_weak_boost[1.10]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[bes_boost_bid_support] adv[222] bes_boost_type_bit->[64], bes_boost_bid_delta[1200] "\
                "bid_delta_vector->[1200]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


        exp_str = "[bes_boost_bid_support] enable_bes_weak_boost before: adv[222], bes_boost_type[64], "\
                "bes_boost_bid_delta[1200], adv->bid_ratio[0.96], adv->bid[32]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_boost_bid_support] enable_bes_weak_boost after: adv[222], bes_boost_type[64], "\
                "bes_boost_bid_delta[1200], adv->bid_ratio[0.96], adv->bid[1235]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_new_trade_crowds_boost(self):
        """
        boost_type = 16384
        单媒体用户刷次扶持
        """

        # 基础流量配置
        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"crowd_tags","value":"4#58|6#10|10#1"},' \
                '{"key":"device_id","value":"idfa_test_123"},' \
                '{"key":"refresh_count","value":"5"},' \
                '{"key":"ori_fc_ratio","value":"0.60"},' \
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
            "DYNC_bes_compet_boost_shuaci":"1",
            "DYNC_enable_mt_comp_level_into_afdbes":"1",
            "DYNC_bes_bidding_ee_v1":"1",
            "DYNC_bes_bidding_ee_v2":"1",
            "DYNC_bes_bidding_ee_v1_test":"1",
            "DYNC_enable_mining_type_branch":"1",
            "DYNC_enable_compet_price":"1",
            "DYNC_enable_feed_ad_entity_tag_asp":"1",
            "DYNC_bes_compet_boost_shuaci_transfer":"1",
            "DYNC_bes_compet_boost_v3":"1",
            "DYNC_bes_boost_weak_move":"1",
            "DYNC_enable_bes_weak_boost":"1",
            "DYNC_bes_remarket_week_biddelta":"1",
            "DYNC_enable_new_trade_crowd_tags_support":"1",
            "DYNC_parse_crowd_tags":"1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        # self.t.feedas.ModifyConfByCfmod("global_params", "new_trade_device_pv_buk_info", \
        #         "1:1,2:2,3:3,8:4,30:5,50:6,100:7")
        # self.t.feedas.ModifyConfByCfmod("global_params", "new_trade_device_pv_buk_info", \
        #         "1:1,2:2,3:3,4:8,50:30,6:50,7:100")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_boost_type_bit_list", "0,2,3,4,6,8,14")

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]."\
                "plugin_desc[plugin_name=set_tu_userid_q_bucket].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.fc_support_truncate_num", 10)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.ee_fc_ratio_min", 0.4)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.ee_fc_ratio_max", 2.0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.fc_max_adcpm", 1000000000)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=dedup]." \
                "plugin_desc[plugin_name=dedup_proc].alive", 0)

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

        trade_crowd_support = NewTradeCrowdSupport()
        trade_crowd_support.append(**{"userid":222, "cmatch":700, "appsid":"1288_appsid", "tu":"1288_tu", \
                "pv_thr": -3, "crowds_tag_buk": "[\t-3\t1.5\t1000\t-2\t1.0\t100\t-1\t1.0\t100\t0\t1.0\t"\
                "100\t1\t1.1\t100\t2\t1.2\t200\t3\t1.3\t300\t10\t1.4\t100\t50\t1.5\t500\t100\t1.6\t600\t]"})
        trade_crowd_support.append(**{"userid":333, "cmatch":700, "appsid":"1288_appsid", "tu":"1288_tu", \
                "pv_thr": -3, "crowds_tag_buk": "[\t]"})
        self.t.feedas.setReloadFile(NewTradeCrowdSupport, trade_crowd_support)        

        ### 再营销精排弱扶持词表
        # weak_support_bid_ratio_dict = WeakSupportBidDeltaDict()
        # weak_support_bid_ratio_dict.append(**{"mining_type":22, "user_id":222, "bid_ratio":1.1, \
        #         "bid_delta": 1200})
        # weak_support_bid_ratio_dict.append(**{"mining_type":33, "user_id":333, "bid_ratio":1.1, \
        #         "bid_delta": 2200})
        # self.t.feedas.setReloadFile(WeakSupportBidDeltaDict, weak_support_bid_ratio_dict)

        
        ### 刷次映射档位词表
        bes_compet_shuaci_dict = BesCompetShuaciDict()
        bes_compet_shuaci_dict.append(**{"cmatch":700, "app_sid":'1288_appsid', "tu":'1288_tu',
            "bes_compet_shuaci_bucket":"[\t10\t1\t20\t2\t30\t3\t]"})
        self.t.feedas.setReloadFile(BesCompetShuaciDict, bes_compet_shuaci_dict)

        ### 高精准分支拆分词表
        bes_mining_type_branch_dict = BesMiningTypeBranchDict()
        bes_mining_type_branch_dict.append(**{"mining_type":22, "trigger_level": 2})
        bes_mining_type_branch_dict.append(**{"mining_type":33, "trigger_level": 3})
        self.t.feedas.setReloadFile(BesMiningTypeBranchDict, bes_mining_type_branch_dict)

        ### 竞败价格分档标记词表
        bes_compet_price_dict = BesCompetPriceDict()
        bes_compet_price_dict.append(**{"cmatch":700, "app_sid": '1288_appsid', "tu": '1288_tu',
                "compet_dsp": 3, "user_id": 333, "compet_level_info": "[\t0\t10\t1\t1.2\t0\t]"})
        bes_compet_price_dict.append(**{"cmatch":700, "app_sid": '1288_appsid', "tu": '1288_tu',
                "compet_dsp": 3, "user_id": 444, "compet_level_info": "[\t0\t10\t1\t1.2\t0\t15\t25\t2\t1.5\t0\t]"})
        bes_compet_price_dict.append(**{"cmatch":700, "app_sid": '1288_appsid', "tu": '1288_tu',
                "compet_dsp": 3, "user_id": 555, "compet_level_info": "[\t10\t20\t1\t1.4\t0\t30\t50\t2\t1.5\t0\t]"})
        self.t.feedas.setReloadFile(BesCompetPriceDict, bes_compet_price_dict)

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

        ### roiq分桶
        tu_userid_roiq_bucket_dict = TuUseridRoiqBucketDict()
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288_tu", "user_id":222, \
            "tu_userid_roiq_bucket":"[\t100\t1\t2000\t2\t30000\t3\t400000\t4\t1000000\t5\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288_tu", "user_id":333, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288_appsid", "user_id":555, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        self.t.feedas.setReloadFile(TuUseridRoiqBucketDict, tu_userid_roiq_bucket_dict)

        ### fc_ratio词表
        bes_fc_ratio_dict = BesFcRatioDict()
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288_tu", "user_id":222, "shuaci_level":1,\
            "roiq_bucket":2, "compet_effect": 0, "ee_ratio": 1.2})
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288_tu", "user_id":333, "shuaci_level":-10,\
            "roiq_bucket":3, "compet_effect": 0, "ee_ratio": 1.3})
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288_tu", "user_id":555, "shuaci_level":-10,\
            "roiq_bucket":-10, "compet_effect": 1, "ee_ratio": 1.5})
        self.t.feedas.setReloadFile(BesFcRatioDict, bes_fc_ratio_dict)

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
        exp_str = "insert to adx_crowd_tags_info, crowd_tag[4], tag_info[58]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "insert to adx_crowd_tags_info, crowd_tag[6], tag_info[10]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "insert to adx_crowd_tags_info, crowd_tag[10], tag_info[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "hit new_trade_crowd_tags_support: user[222] appsid[1288_appsid] tu[1288_tu] " \
                "single_device_pv[10] got biddelta[100] and bidratio[1.400000] for supportid[14], " \
                "is_bes_boost_adv[1] bes_boost_type[16384] bes_support_type[16384], " \
                "bes_boost_bid_ratio_vector->[1.400000] bes_boost_bid_delta_vector->[100]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "userid[222] appsid[1288_appsid] tu[1288_tu] get_device_pv[10] from crowd_tags, support_thr[-3]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[222] bes_boost_type_bit->[16384], bes_boost_bid_delta[100] bid_delta_vector->[100]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "enable_bes_weak_boost after: adv[222], bes_boost_type[16384], "\
              "bes_boost_bid_delta[100], adv->bid_ratio[0.96], adv->bid[144]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "enable_bes_weak_boost before: adv[222], bes_boost_type[16384], "\
        "bes_boost_bid_delta[100], adv->bid_ratio[1.40], adv->bid[32]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_new_trade_crowds_boost_2(self):
        """
        boost_type = 16384
        单媒体用户刷次扶持
        """

        # 基础流量配置
        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"crowd_tags","value":"4#58|6#-2|10#1"},' \
                '{"key":"device_id","value":"idfa_test_123"},' \
                '{"key":"refresh_count","value":"5"},' \
                '{"key":"ori_fc_ratio","value":"0.60"},' \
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
            "DYNC_bes_compet_boost_shuaci":"1",
            "DYNC_enable_mt_comp_level_into_afdbes":"1",
            "DYNC_bes_bidding_ee_v1":"1",
            "DYNC_bes_bidding_ee_v2":"1",
            "DYNC_bes_bidding_ee_v1_test":"1",
            "DYNC_enable_mining_type_branch":"1",
            "DYNC_enable_compet_price":"1",
            "DYNC_enable_feed_ad_entity_tag_asp":"1",
            "DYNC_bes_compet_boost_shuaci_transfer":"1",
            "DYNC_bes_compet_boost_v3":"1",
            "DYNC_bes_boost_weak_move":"1",
            "DYNC_enable_bes_weak_boost":"1",
            "DYNC_bes_remarket_week_biddelta":"1",
            "DYNC_enable_new_trade_crowd_tags_support":"1",
            "DYNC_parse_crowd_tags":"1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]."\
                "plugin_desc[plugin_name=set_tu_userid_q_bucket].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.fc_support_truncate_num", 10)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.ee_fc_ratio_min", 0.4)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.ee_fc_ratio_max", 2.0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.fc_max_adcpm", 1000000000)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=dedup]." \
                "plugin_desc[plugin_name=dedup_proc].alive", 0)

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

        trade_crowd_support = NewTradeCrowdSupport()
        # trade_crowd_support.append(**{"userid":222, "cmatch":700, "appsid":"1288_appsid", "tu":"*", \
        #         "pv_thr": -3, "crowds_tag_buk": "[\t-3\t1.5\t1000\t-2\t1.0\t100\t-1\t1.0\t100\t0\t1.0\t"\
        #         "100\t1\t1.1\t100\t2\t1.2\t200\t3\t1.3\t300\t10\t1.4\t100\t50\t1.5\t500\t100\t1.6\t600\t]"})
        trade_crowd_support.append(**{"userid":222, "cmatch":700, "appsid":"1288_appsid", "tu":"1288_tu", \
                "pv_thr": -3, "crowds_tag_buk": "[\t-3\t1.5\t1000\t-2\t1.0\t100\t-1\t1.0\t100\t0\t1.0\t"\
                "100\t1\t1.1\t100\t2\t1.2\t200\t3\t1.3\t300\t10\t1.4\t100\t50\t1.5\t500\t100\t1.6\t600\t]"})
        self.t.feedas.setReloadFile(NewTradeCrowdSupport, trade_crowd_support)            

        ### 再营销精排弱扶持词表
        weak_support_bid_ratio_dict = WeakSupportBidDeltaDict()
        weak_support_bid_ratio_dict.append(**{"mining_type":22, "user_id":222, "bid_ratio":1.1, \
                "bid_delta": 1200})
        weak_support_bid_ratio_dict.append(**{"mining_type":33, "user_id":333, "bid_ratio":1.1, \
                "bid_delta": 2200})
        self.t.feedas.setReloadFile(WeakSupportBidDeltaDict, weak_support_bid_ratio_dict)

        
        ### 刷次映射档位词表
        bes_compet_shuaci_dict = BesCompetShuaciDict()
        bes_compet_shuaci_dict.append(**{"cmatch":700, "app_sid":'1288_appsid', "tu":'1288_tu',
            "bes_compet_shuaci_bucket":"[\t10\t1\t20\t2\t30\t3\t]"})
        self.t.feedas.setReloadFile(BesCompetShuaciDict, bes_compet_shuaci_dict)

        ### 高精准分支拆分词表
        bes_mining_type_branch_dict = BesMiningTypeBranchDict()
        bes_mining_type_branch_dict.append(**{"mining_type":22, "trigger_level": 2})
        bes_mining_type_branch_dict.append(**{"mining_type":33, "trigger_level": 3})
        self.t.feedas.setReloadFile(BesMiningTypeBranchDict, bes_mining_type_branch_dict)

        ### 竞败价格分档标记词表
        bes_compet_price_dict = BesCompetPriceDict()
        bes_compet_price_dict.append(**{"cmatch":700, "app_sid": '1288_appsid', "tu": '1288_tu',
                "compet_dsp": 3, "user_id": 333, "compet_level_info": "[\t0\t10\t1\t1.2\t0\t]"})
        bes_compet_price_dict.append(**{"cmatch":700, "app_sid": '1288_appsid', "tu": '1288_tu',
                "compet_dsp": 3, "user_id": 444, "compet_level_info": "[\t0\t10\t1\t1.2\t0\t15\t25\t2\t1.5\t0\t]"})
        bes_compet_price_dict.append(**{"cmatch":700, "app_sid": '1288_appsid', "tu": '1288_tu',
                "compet_dsp": 3, "user_id": 555, "compet_level_info": "[\t10\t20\t1\t1.4\t0\t30\t50\t2\t1.5\t0\t]"})
        self.t.feedas.setReloadFile(BesCompetPriceDict, bes_compet_price_dict)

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

        ### roiq分桶
        tu_userid_roiq_bucket_dict = TuUseridRoiqBucketDict()
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288_tu", "user_id":222, \
            "tu_userid_roiq_bucket":"[\t100\t1\t2000\t2\t30000\t3\t400000\t4\t1000000\t5\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288_tu", "user_id":333, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288_appsid", "user_id":555, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        self.t.feedas.setReloadFile(TuUseridRoiqBucketDict, tu_userid_roiq_bucket_dict)

        ### fc_ratio词表
        bes_fc_ratio_dict = BesFcRatioDict()
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288_tu", "user_id":222, "shuaci_level":1,\
            "roiq_bucket":2, "compet_effect": 0, "ee_ratio": 1.2})
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288_tu", "user_id":333, "shuaci_level":-10,\
            "roiq_bucket":3, "compet_effect": 0, "ee_ratio": 1.3})
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288_tu", "user_id":555, "shuaci_level":-10,\
            "roiq_bucket":-10, "compet_effect": 1, "ee_ratio": 1.5})
        self.t.feedas.setReloadFile(BesFcRatioDict, bes_fc_ratio_dict)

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
        exp_str = "parse crowd_tags in general_trans_data."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "hit new_trade_crowd_tags_support: user[222] appsid[1288_appsid] " \
                "tu[1288_tu] single_device_pv[-2] got biddelta[100] and bidratio[1.000000]" \
                " for supportid[14], is_bes_boost_adv[1] bes_boost_type[16384] bes_support_type[16384]" \
                ", bes_boost_bid_ratio_vector->[1.000000] bes_boost_bid_delta_vector->[100]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_cpa_space_boost(self):
        """
        boost_type = 65536
        再营销精排弱扶持
        """

        # 基础流量配置
        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"device_id","value":"idfa_test_123"},' \
                '{"key":"refresh_count","value":"5"},' \
                '{"key":"ori_fc_ratio","value":"0.60"},' \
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
            "DYNC_bes_compet_boost_shuaci":"1",
            "DYNC_enable_mt_comp_level_into_afdbes":"1",
            "DYNC_bes_bidding_ee_v1":"1",
            "DYNC_bes_bidding_ee_v2":"1",
            "DYNC_bes_bidding_ee_v1_test":"1",
            "DYNC_enable_mining_type_branch":"1",
            "DYNC_enable_compet_price":"1",
            "DYNC_enable_feed_ad_entity_tag_asp":"1",
            "DYNC_bes_compet_boost_shuaci_transfer":"1",
            "DYNC_bes_compet_boost_v3":"1",
            "DYNC_bes_boost_weak_move":"1",
            "DYNC_enable_bes_weak_boost":"1",
            "DYNC_bes_tcharge_space_support":"1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]."\
                "plugin_desc[plugin_name=set_tu_userid_q_bucket].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.fc_support_truncate_num", 10)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.ee_fc_ratio_min", 0.4)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.ee_fc_ratio_max", 2.0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.fc_max_adcpm", 1000000000)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=dedup]." \
                "plugin_desc[plugin_name=dedup_proc].alive", 0)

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

        ### 再营销精排弱扶持词表
        bes_cpa_space_dict = BesTchargeSpaceSupportDict()
        bes_cpa_space_dict.append(**{"userid": 222, "cmatch": 700, "appsid": "1288_appsid", "tu": "1288_tu",\
                "ratio":1.1, "delta": 1200})
        self.t.feedas.setReloadFile(BesTchargeSpaceSupportDict, bes_cpa_space_dict)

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

        
        # 再营销精排弱扶持 读取词表
        exp_str = "[bes_boost_set_status_new] hit cpa_space_support_dict: user[222] cmatch[700] appsid[1288_appsid] "\
                "tu[1288_tu] and got biddelta[1200] and bidratio[1.100000] for supportid[16], is_bes_boost_adv[1] "\
                "bes_boost_type[65536] bes_support_type[65536], bes_boost_bid_ratio_vector->[1.100000] "\
                "bes_boost_bid_delta_vector->[1200]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "[bes_boost_set_status_new] miss cpa_space_support_dict: user[333] "\
                "cmatch[700] appsid[1288_appsid] tu[1288_tu]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # 溢价生效
        exp_str = "bes_boost_bid_ratio with cpa_space_support[1.10]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "enable_bes_cpa_space_bid_ratio_support: adv[222], bes_boost_type[65536], enable_ratio[1]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "adv idea_id[222] adjust bid, is_bes_boost_adv[1] bes_support_type[65536] bes_boost_type[65536] "\
                "before_bid[32]->bid[35] sort_cpm[350000.0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

