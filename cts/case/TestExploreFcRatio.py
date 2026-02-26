#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: mengyuwei
@copyright: Baidu Inc
@date: 2022.04.01
"""
from lib.feedasmodule.feedas_import import *
import time

class TestBesSupport7(FeedAsCase):
    """
    TestBesSupport7
    """
    OWNER = "mengyuwei"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = ['test_1', 'test_2', 'test_3', 'test_4', 'test_5', 'test_6', 'test_mtcomp_retreat_eefc']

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
            "DYNC_general_add_k_field": "1",
            "DYNC_bes_third_adx_calc_cpm_by_bid": "1",
            "DYNC_bes_third_adx_update_fix": "1",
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
        ### 助攻配置
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=43].stra_desc[name=data_prepare]"\
                ".plugin_desc[plugin_name=process_assistq_before_predictor].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=43].stra_desc[name=data_prepare]"\
                ".plugin_desc[plugin_name=bagging_q_with_assistq].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=43].stra_desc[name=data_prepare]"\
                ".plugin_desc[plugin_name=process_assistq_before_predictor]"
                ".plugin_params.assistq_industry_interest_thresholds[1].interest_id", 50002)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=43].stra_desc[name=data_prepare]"\
                ".plugin_desc[plugin_name=process_assistq_before_predictor]"
                ".plugin_params.assistq_industry_interest_thresholds[2].interest_id", 50002)

        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase].models[model_name=bes_assistq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase]."\
                "models[model_name=bes_assistq].predict_condition", "default_no_condition")
        self.t.feedas.InsertConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase].models[model_name=bes_assistq].assistq_type", 0)
        self.t.feedas.InsertConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase]."\
                "models[model_name=bes_assistq].predict_condition_ad", "assistq_condition_adv")

        # bes_assistq1
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase].models[model_name=bes_assistq1].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase]."\
                "models[model_name=bes_assistq1].predict_condition", "default_no_condition")
        self.t.feedas.InsertConfByCfmod("new_predictor_models",\
                "new_predict_phases[phase_name=unified_predict_phase].models[model_name=bes_assistq1].assistq_type", 1)
        self.t.feedas.InsertConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase]."
                "models[model_name=bes_assistq1].predict_condition_ad",
                "assistq_condition_adv")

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
                "DYNC_bes_mvp_update_cpc_fix": "1",
                "DYNC_bes_change_gfp": "1",
                "DYNC_rec_reason_us_freq_data": "1",
                "DYNC_enable_call_to_action_tag_asp": "1",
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

    def test_1(self):
        """
        透传fc_ratio, 根据测试标记, 最终落点和透传各个字段
        """
        ### 流量配置
        # 带价格标签
        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"beid","value":"111111" },' \
                             '{"key":"device_id", "value":"866111038940704" },' \
                             '{"key":"ori_fc_ratio", "value":"0.60"},' \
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
                "req_num_0":6,
                "passport":987654321,
                "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
                "general_trans_data":general_trans_data,
                "shown_info":"",
                "req_print":"wadptid:555555511118888; wuid:wiaui_1309841333_7833; \
                        wosid:1; wbwsver:IE_explorer; wosver:windows; \
                        wbwsid:800; wpt:2; cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        confdict = {
            "DYNC_enable_mt_comp_level_into_afdbes":"1",
            "DYNC_bes_bidding_ee_v1":"1",
            "DYNC_bes_bidding_ee_v1_test":"1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        ### 广告
        ###### 广告桩
        feedbsdata = FeedAsFeedProxyStubData()
        update = [\
            ### ocpc广告(老boost广告 & 刷次扶持广告)
            {"idea_id":111, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":11111111, "plan_id": 111, "unit_id": 111,
                "winfo_id": 111, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
            "general_trans_info":{\
                    "bes_boost_info": {"bes_boost_id": 28416, "bes_boost_type": 8,
                        "bes_boost_target_budget": 80000, "bes_boost_spend_budget": 50000,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & 补余被退场)
            {"idea_id":211, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":21111111, "plan_id": 211, "unit_id": 211,
                "winfo_id": 211, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 54016, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-assitq筛选-查询key=unitid & mining_type)
            {"idea_id":311, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":31111111, "plan_id": 311, "unit_id": 311,
                "winfo_id": 311, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 79616, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-deeproiq筛选-查询key=userid & mining_type)
            {"idea_id":411, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":41111111, "plan_id": 411, "unit_id":411,
                "winfo_id": 411, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 105216, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(mvp补余/已填充广告-roiq筛选-查询key=unitid)
            {"idea_id":511, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":51111111, "plan_id": 511, "unit_id": 511,
                "winfo_id": 511, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000},
            ### ocpc广告(mvp补余/已填充广告-ctrq筛选-查询key=userid)
            {"idea_id":611, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":61111111, "plan_id": 611, "unit_id": 611,
                "winfo_id": 611, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000},
            ### ocpc广告(冷启动广告 & 补余广告-被退场)
            {"idea_id":711, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":71111111, "plan_id": 711, "unit_id": 711,
                "winfo_id": 711, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 182016, "bes_boost_type": 8,
                            "bes_boost_target_budget": 80000, "bes_boost_spend_budget": 50000,
                            "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### cpc广告(冷启动广告扶持)
            {"idea_id":811, "bid":30, "ad_type":188, "bid_type": 1,
                "user_id":81111111, "plan_id": 811, "unit_id": 811,
                "winfo_id": 811, "match_type": 0, "mining_type": 0},
            ### cpc广告(普通广告，预计top1)
            {"idea_id":911, "bid":32, "ad_type":188, "bid_type": 1,
                "user_id":91111111, "plan_id": 911, "unit_id": 911,
                "winfo_id": 911, "match_type": 0, "mining_type": 0},]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        ### gfp一价配置词表
        bes_generalized_first_price_dict = BesGeneralizedFirstPriceDict()
        bes_generalized_first_price_dict.append(**{"cmatch": 700, "app_sid": "1288_appsid", \
                "tu":"1288_tu", "cpx_price_ratio": 0.9})
        self.t.feedas.setReloadFile(BesGeneralizedFirstPriceDict, bes_generalized_first_price_dict)

        ###### ctrq
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":111, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":211, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":311, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":411, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":511, "ctrq":40000})
        idea_ctrq_dict.append(**{"idea_id":611, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":711, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":811, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":911, "ctrq":10000})
        self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)

        ### roiq
        results = [\
                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.004, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.004, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.004, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},]
        self.t.new_predictor_stub.setFeedBesRoiqData(results)

        ### 发送请求
        self.t.feedas.restart()
        self.t.tester.sendReq()

        # 解析上游透传字段
        exp_str = "ori_fc_ratio[0.600000] from general_trans_data"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # 调整分层后报价
        exp_str = "before limit cur adv[911], bid_type[1], ee_fc_label[1] ee_ratio[1.100000] ee_fc_ratio[0.660000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "after limit cur adv[911], bid_type[1], ee_fc_label[1] ee_ratio[1.100000] ee_fc_ratio[0.660000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "cur adv[911], bid_type[1], ee_fc_label[1] ee_ratio[1.100000] ee_fc_ratio[0.660000], "\
                "ad_cpm[168000] ee_fc_adcpm[110880]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # 计费日志落点
        exp_str = "adv idea_id[911] add ee_fc_label[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # als落点
        exp_str = "ad_extra_info_pb set adv[911] rec_reason_sign[1_1.100000_0.600000_0.660000_110880]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # asp落点
        exp_str = "im_ad_print adv[911] set call_to_action_text[1_1.100000_0.600000_0.660000_110880]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # bes透传
        exp_str = "adv[911] ee_fc_label[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[911] ori_fc_ratio[0.600000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[911] ee_fc_ratio[0.660000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[911] ee_fc_adcpm[110880]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_2(self):
        """
        1.透传fc_ratio, 根据测试标记, 最终落点和透传各个字段
        2.打到上界
        """
        ### 流量配置
        # 带价格标签
        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"beid","value":"111111" },' \
                             '{"key":"device_id", "value":"866111038940704" },' \
                             '{"key":"ori_fc_ratio", "value":"0.60"},' \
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
                "req_num_0":6,
                "passport":987654321,
                "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
                "general_trans_data":general_trans_data,
                "shown_info":"",
                "req_print":"wadptid:555555511118888; wuid:wiaui_1309841333_7833; \
                        wosid:1; wbwsver:IE_explorer; wosver:windows; \
                        wbwsid:800; wpt:2; cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        confdict = {
            "DYNC_enable_mt_comp_level_into_afdbes":"1",
            "DYNC_bes_bidding_ee_v1":"1",
            "DYNC_bes_bidding_ee_v1_test":"1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.ee_fc_ratio_min", 0.4)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.ee_fc_ratio_max", 0.65)

        ### 广告
        ###### 广告桩
        feedbsdata = FeedAsFeedProxyStubData()
        update = [\
            ### ocpc广告(老boost广告 & 刷次扶持广告)
            {"idea_id":111, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":11111111, "plan_id": 111, "unit_id": 111,
                "winfo_id": 111, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
            "general_trans_info":{\
                    "bes_boost_info": {"bes_boost_id": 28416, "bes_boost_type": 8,
                        "bes_boost_target_budget": 80000, "bes_boost_spend_budget": 50000,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & 补余被退场)
            {"idea_id":211, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":21111111, "plan_id": 211, "unit_id": 211,
                "winfo_id": 211, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 54016, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-assitq筛选-查询key=unitid & mining_type)
            {"idea_id":311, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":31111111, "plan_id": 311, "unit_id": 311,
                "winfo_id": 311, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 79616, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-deeproiq筛选-查询key=userid & mining_type)
            {"idea_id":411, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":41111111, "plan_id": 411, "unit_id":411,
                "winfo_id": 411, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 105216, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(mvp补余/已填充广告-roiq筛选-查询key=unitid)
            {"idea_id":511, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":51111111, "plan_id": 511, "unit_id": 511,
                "winfo_id": 511, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000},
            ### ocpc广告(mvp补余/已填充广告-ctrq筛选-查询key=userid)
            {"idea_id":611, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":61111111, "plan_id": 611, "unit_id": 611,
                "winfo_id": 611, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000},
            ### ocpc广告(冷启动广告 & 补余广告-被退场)
            {"idea_id":711, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":71111111, "plan_id": 711, "unit_id": 711,
                "winfo_id": 711, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 182016, "bes_boost_type": 8,
                            "bes_boost_target_budget": 80000, "bes_boost_spend_budget": 50000,
                            "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### cpc广告(冷启动广告扶持)
            {"idea_id":811, "bid":30, "ad_type":188, "bid_type": 1,
                "user_id":81111111, "plan_id": 811, "unit_id": 811,
                "winfo_id": 811, "match_type": 0, "mining_type": 0},
            ### cpc广告(普通广告，预计top1)
            {"idea_id":911, "bid":32, "ad_type":188, "bid_type": 1,
                "user_id":91111111, "plan_id": 911, "unit_id": 911,
                "winfo_id": 911, "match_type": 0, "mining_type": 0},]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        ### gfp一价配置词表
        bes_generalized_first_price_dict = BesGeneralizedFirstPriceDict()
        bes_generalized_first_price_dict.append(**{"cmatch": 700, "app_sid": "1288_appsid", \
                "tu":"1288_tu", "cpx_price_ratio": 0.9})
        self.t.feedas.setReloadFile(BesGeneralizedFirstPriceDict, bes_generalized_first_price_dict)

        ###### ctrq
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":111, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":211, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":311, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":411, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":511, "ctrq":40000})
        idea_ctrq_dict.append(**{"idea_id":611, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":711, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":811, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":911, "ctrq":10000})
        self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)

        ### roiq
        results = [\
                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.004, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.004, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.004, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},]
        self.t.new_predictor_stub.setFeedBesRoiqData(results)

        ### 发送请求
        self.t.feedas.restart()
        self.t.tester.sendReq()

        # 解析上游透传字段
        exp_str = "ori_fc_ratio[0.600000] from general_trans_data"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # 调整分层后报价
        exp_str = "before limit cur adv[911], bid_type[1], ee_fc_label[1] ee_ratio[1.100000] ee_fc_ratio[0.660000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "after limit cur adv[911], bid_type[1], ee_fc_label[1] ee_ratio[1.100000] ee_fc_ratio[0.650000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "cur adv[911], bid_type[1], ee_fc_label[1] ee_ratio[1.100000] ee_fc_ratio[0.650000], "\
                "ad_cpm[168000] ee_fc_adcpm[109199]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_3(self):
        """
        1.透传fc_ratio, 根据测试标记, 最终落点和透传各个字段
        2.打到上界
        """
        ### 流量配置
        # 带价格标签
        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"beid","value":"111111" },' \
                             '{"key":"device_id", "value":"866111038940704" },' \
                             '{"key":"ori_fc_ratio", "value":"0.60"},' \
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
                "req_num_0":6,
                "passport":987654321,
                "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
                "general_trans_data":general_trans_data,
                "shown_info":"",
                "req_print":"wadptid:555555511118888; wuid:wiaui_1309841333_7833; \
                        wosid:1; wbwsver:IE_explorer; wosver:windows; \
                        wbwsid:800; wpt:2; cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        confdict = {
            "DYNC_enable_mt_comp_level_into_afdbes":"1",
            "DYNC_bes_bidding_ee_v1":"1",
            "DYNC_bes_bidding_ee_v1_test":"1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.ee_fc_ratio_min", 0.70)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.ee_fc_ratio_max", 2.0)

        ### 广告
        ###### 广告桩
        feedbsdata = FeedAsFeedProxyStubData()
        update = [\
            ### ocpc广告(老boost广告 & 刷次扶持广告)
            {"idea_id":111, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":11111111, "plan_id": 111, "unit_id": 111,
                "winfo_id": 111, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
            "general_trans_info":{\
                    "bes_boost_info": {"bes_boost_id": 28416, "bes_boost_type": 8,
                        "bes_boost_target_budget": 80000, "bes_boost_spend_budget": 50000,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & 补余被退场)
            {"idea_id":211, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":21111111, "plan_id": 211, "unit_id": 211,
                "winfo_id": 211, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 54016, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-assitq筛选-查询key=unitid & mining_type)
            {"idea_id":311, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":31111111, "plan_id": 311, "unit_id": 311,
                "winfo_id": 311, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 79616, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-deeproiq筛选-查询key=userid & mining_type)
            {"idea_id":411, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":41111111, "plan_id": 411, "unit_id":411,
                "winfo_id": 411, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 105216, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(mvp补余/已填充广告-roiq筛选-查询key=unitid)
            {"idea_id":511, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":51111111, "plan_id": 511, "unit_id": 511,
                "winfo_id": 511, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000},
            ### ocpc广告(mvp补余/已填充广告-ctrq筛选-查询key=userid)
            {"idea_id":611, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":61111111, "plan_id": 611, "unit_id": 611,
                "winfo_id": 611, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000},
            ### ocpc广告(冷启动广告 & 补余广告-被退场)
            {"idea_id":711, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":71111111, "plan_id": 711, "unit_id": 711,
                "winfo_id": 711, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 182016, "bes_boost_type": 8,
                            "bes_boost_target_budget": 80000, "bes_boost_spend_budget": 50000,
                            "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### cpc广告(冷启动广告扶持)
            {"idea_id":811, "bid":30, "ad_type":188, "bid_type": 1,
                "user_id":81111111, "plan_id": 811, "unit_id": 811,
                "winfo_id": 811, "match_type": 0, "mining_type": 0},
            ### cpc广告(普通广告，预计top1)
            {"idea_id":911, "bid":32, "ad_type":188, "bid_type": 1,
                "user_id":91111111, "plan_id": 911, "unit_id": 911,
                "winfo_id": 911, "match_type": 0, "mining_type": 0},]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        ### gfp一价配置词表
        bes_generalized_first_price_dict = BesGeneralizedFirstPriceDict()
        bes_generalized_first_price_dict.append(**{"cmatch": 700, "app_sid": "1288_appsid", \
                "tu":"1288_tu", "cpx_price_ratio": 0.9})
        self.t.feedas.setReloadFile(BesGeneralizedFirstPriceDict, bes_generalized_first_price_dict)

        ###### ctrq
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":111, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":211, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":311, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":411, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":511, "ctrq":40000})
        idea_ctrq_dict.append(**{"idea_id":611, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":711, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":811, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":911, "ctrq":10000})
        self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)

        ### roiq
        results = [\
                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.004, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.004, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.004, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},]
        self.t.new_predictor_stub.setFeedBesRoiqData(results)

        ### 发送请求
        self.t.feedas.restart()
        self.t.tester.sendReq()

        # 解析上游透传字段
        exp_str = "ori_fc_ratio[0.600000] from general_trans_data"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # 调整分层后报价
        exp_str = "before limit cur adv[911], bid_type[1], ee_fc_label[1] ee_ratio[1.100000] ee_fc_ratio[0.660000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "after limit cur adv[911], bid_type[1], ee_fc_label[1] ee_ratio[1.100000] ee_fc_ratio[0.700000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "cur adv[911], bid_type[1], ee_fc_label[1] ee_ratio[1.100000] ee_fc_ratio[0.700000], "\
                "ad_cpm[168000] ee_fc_adcpm[117600]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_4(self):
        """
        1.透传fc_ratio, 根据测试标记, 最终落点和透传各个字段
        2.打到上界
        """
        ### 流量配置
        # 带价格标签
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
                "req_num_0":6,
                "passport":987654321,
                "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
                "general_trans_data":general_trans_data,
                "shown_info":"",
                "req_print":"wadptid:555555511118888; wuid:wiaui_1309841333_7833; \
                        wosid:1; wbwsver:IE_explorer; wosver:windows; \
                        wbwsid:800; wpt:2; cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        confdict = {
            "DYNC_enable_mt_comp_level_into_afdbes":"1",
            "DYNC_bes_bidding_ee_v1":"1",
            "DYNC_bes_bidding_ee_v1_test":"1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.ee_fc_ratio_min", 0.4)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.ee_fc_ratio_max", 2.0)

        ### 广告
        ###### 广告桩
        feedbsdata = FeedAsFeedProxyStubData()
        update = [\
            ### ocpc广告(老boost广告 & 刷次扶持广告)
            {"idea_id":111, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":11111111, "plan_id": 111, "unit_id": 111,
                "winfo_id": 111, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
            "general_trans_info":{\
                    "bes_boost_info": {"bes_boost_id": 28416, "bes_boost_type": 8,
                        "bes_boost_target_budget": 80000, "bes_boost_spend_budget": 50000,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & 补余被退场)
            {"idea_id":211, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":21111111, "plan_id": 211, "unit_id": 211,
                "winfo_id": 211, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 54016, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-assitq筛选-查询key=unitid & mining_type)
            {"idea_id":311, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":31111111, "plan_id": 311, "unit_id": 311,
                "winfo_id": 311, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 79616, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-deeproiq筛选-查询key=userid & mining_type)
            {"idea_id":411, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":41111111, "plan_id": 411, "unit_id":411,
                "winfo_id": 411, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 105216, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(mvp补余/已填充广告-roiq筛选-查询key=unitid)
            {"idea_id":511, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":51111111, "plan_id": 511, "unit_id": 511,
                "winfo_id": 511, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000},
            ### ocpc广告(mvp补余/已填充广告-ctrq筛选-查询key=userid)
            {"idea_id":611, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":61111111, "plan_id": 611, "unit_id": 611,
                "winfo_id": 611, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000},
            ### ocpc广告(冷启动广告 & 补余广告-被退场)
            {"idea_id":711, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":71111111, "plan_id": 711, "unit_id": 711,
                "winfo_id": 711, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 182016, "bes_boost_type": 8,
                            "bes_boost_target_budget": 80000, "bes_boost_spend_budget": 50000,
                            "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### cpc广告(冷启动广告扶持)
            {"idea_id":811, "bid":30, "ad_type":188, "bid_type": 1,
                "user_id":81111111, "plan_id": 811, "unit_id": 811,
                "winfo_id": 811, "match_type": 0, "mining_type": 0},
            ### cpc广告(普通广告，预计top1)
            {"idea_id":911, "bid":32, "ad_type":188, "bid_type": 1,
                "user_id":91111111, "plan_id": 911, "unit_id": 911,
                "winfo_id": 911, "match_type": 0, "mining_type": 0},]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        ### gfp一价配置词表
        bes_generalized_first_price_dict = BesGeneralizedFirstPriceDict()
        bes_generalized_first_price_dict.append(**{"cmatch": 700, "app_sid": "1288_appsid", \
                "tu":"1288_tu", "cpx_price_ratio": 0.9})
        self.t.feedas.setReloadFile(BesGeneralizedFirstPriceDict, bes_generalized_first_price_dict)

        ###### ctrq
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":111, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":211, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":311, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":411, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":511, "ctrq":40000})
        idea_ctrq_dict.append(**{"idea_id":611, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":711, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":811, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":911, "ctrq":10000})
        self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)

        ### roiq
        results = [\
                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.004, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.004, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.004, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},]
        self.t.new_predictor_stub.setFeedBesRoiqData(results)

        ### 发送请求
        self.t.feedas.restart()
        self.t.tester.sendReq()

        # 解析上游透传字段
        exp_str = "ori_fc_ratio[0.600000] from general_trans_data"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "ori_fc_ratio[0.000000] < 1e-6, return ..."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_5(self):
        """
        1.透传fc_ratio, 根据测试标记, 最终落点和透传各个字段
        2.bes_trunc_bid_by_bidtype插件的BesMaxbidTargetEcpmDict词表修改target_ecpm和ee_fc_ratio_min
        """
        ### 流量配置
        # 带价格标签
        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"beid","value":"111111" },' \
                             '{"key":"device_id", "value":"866111038940704" },' \
                             '{"key":"ori_fc_ratio", "value":"0.60"},' \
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
                "req_num_0":6,
                "passport":987654321,
                "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
                "general_trans_data":general_trans_data,
                "shown_info":"",
                "req_print":"wadptid:555555511118888; wuid:wiaui_1309841333_7833; \
                        wosid:1; wbwsver:IE_explorer; wosver:windows; \
                        wbwsid:800; wpt:2; cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        confdict = {
            "DYNC_enable_mt_comp_level_into_afdbes":"1",
            "DYNC_bes_bidding_ee_v1":"1",
            "DYNC_bes_bidding_ee_v1_test":"1",
            "DYNC_enable_raise_max_bid": "1",
            "DYNC_enable_target_ecpm": "1",
            "DYNC_enable_ee_fc_als_normal": "1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.ee_fc_ratio_min", 0.70)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.ee_fc_ratio_max", 2.0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=smart_bid]."\
                "plugin_desc[plugin_name=bes_trunc_bid_by_bidtype].alive", 1)

        ### 广告
        ###### 广告桩
        feedbsdata = FeedAsFeedProxyStubData()
        update = [\
            ### ocpc广告(老boost广告 & 刷次扶持广告)
            {"idea_id":111, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":11111111, "plan_id": 111, "unit_id": 111,
                "winfo_id": 111, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
            "general_trans_info":{\
                    "bes_boost_info": {"bes_boost_id": 28416, "bes_boost_type": 8,
                        "bes_boost_target_budget": 80000, "bes_boost_spend_budget": 50000,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & 补余被退场)
            {"idea_id":211, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":21111111, "plan_id": 211, "unit_id": 211,
                "winfo_id": 211, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 54016, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-assitq筛选-查询key=unitid & mining_type)
            {"idea_id":311, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":31111111, "plan_id": 311, "unit_id": 311,
                "winfo_id": 311, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 79616, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-deeproiq筛选-查询key=userid & mining_type)
            {"idea_id":411, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":41111111, "plan_id": 411, "unit_id":411,
                "winfo_id": 411, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 105216, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(mvp补余/已填充广告-roiq筛选-查询key=unitid)
            {"idea_id":511, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":51111111, "plan_id": 511, "unit_id": 511,
                "winfo_id": 511, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000},
            ### ocpc广告(mvp补余/已填充广告-ctrq筛选-查询key=userid)
            {"idea_id":611, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":61111111, "plan_id": 611, "unit_id": 611,
                "winfo_id": 611, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000},
            ### ocpc广告(冷启动广告 & 补余广告-被退场)
            {"idea_id":711, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":71111111, "plan_id": 711, "unit_id": 711,
                "winfo_id": 711, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 182016, "bes_boost_type": 8,
                            "bes_boost_target_budget": 80000, "bes_boost_spend_budget": 50000,
                            "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### cpc广告(冷启动广告扶持)
            {"idea_id":811, "bid":30, "ad_type":188, "bid_type": 1,
                "user_id":81111111, "plan_id": 811, "unit_id": 811,
                "winfo_id": 811, "match_type": 0, "mining_type": 0},
            ### cpc广告(普通广告，预计top1)
            {"idea_id":911, "bid":32, "ad_type":188, "bid_type": 1,
                "user_id":91111111, "plan_id": 911, "unit_id": 911,
                "winfo_id": 911, "match_type": 0, "mining_type": 0},]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        ### gfp一价配置词表
        bes_generalized_first_price_dict = BesGeneralizedFirstPriceDict()
        bes_generalized_first_price_dict.append(**{"cmatch": 700, "app_sid": "1288_appsid", \
                "tu":"1288_tu", "cpx_price_ratio": 0.9})
        self.t.feedas.setReloadFile(BesGeneralizedFirstPriceDict, bes_generalized_first_price_dict)

        ### BesMaxbidTargetEcpmDict
        bes_max_bid_target_ecpm_dict = BesMaxbidTargetEcpmDict()
        bes_max_bid_target_ecpm_dict.append(**{"user_id": 11111111, "media_key": "700", "maxbid": 10, 
                "target_ecpm": 10000, "ee_fc_ratio_min": 0.3})
        bes_max_bid_target_ecpm_dict.append(**{"user_id": 21111111, "media_key": "700", "maxbid": 10, 
                "target_ecpm": 60000, "ee_fc_ratio_min": 0.3})
        self.t.feedas.setReloadFile(BesMaxbidTargetEcpmDict, bes_max_bid_target_ecpm_dict)

        ###### ctrq
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":111, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":211, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":311, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":411, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":511, "ctrq":40000})
        idea_ctrq_dict.append(**{"idea_id":611, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":711, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":811, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":911, "ctrq":10000})
        self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)

        ### roiq
        results = [\
                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.004, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.004, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.004, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},]
        self.t.new_predictor_stub.setFeedBesRoiqData(results)

        

        ### 发送请求
        self.t.feedas.restart()
        self.t.tester.sendReq()

        # 解析上游透传字段
        exp_str = "ori_fc_ratio[0.600000] from general_trans_data"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


        # bes_trunc_bid_by_bidtype插件
        exp_str = "[bes_trunc_bid_by_bidtype] [before_raise_max_bid] adv[11111111] "\
                "cmatch[700], appsid[1288_appsid], tu[1288_tu] before_bid[3], hit_raise_maxbid_flag[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_trunc_bid_by_bidtype] [before_raise_max_bid] adv[21111111] "\
                "cmatch[700], appsid[1288_appsid], tu[1288_tu] before_bid[6], hit_raise_maxbid_flag[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # seek in BesMaxbidTargetEcpmDict
        exp_str = "[bes_trunc_bid_by_bidtype] adv[11111111] bid[3] get in BesMaxbidTargetEcpmDict, "\
                "max_bid[10], target_ecpm[10000], ee_fc_ratio_min[0.30]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_trunc_bid_by_bidtype] adv[21111111] bid[6] get in BesMaxbidTargetEcpmDict, "\
                "max_bid[10], target_ecpm[60000], ee_fc_ratio_min[0.30]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_fc_support] adv[11111111] ee_fc_ratio_min[0.30], ee_fc_ratio[0.60]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_fc_support] adv[21111111] ee_fc_ratio_min[0.30], ee_fc_ratio[0.60]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


        # 重新计算ee_ratio
        exp_str = "[bes_fc_support] adv[11111111] target_ecpm[10000] ad_cpm[60000] ee_ratio[0.1667] ee_fc_label[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_fc_support] adv[21111111] target_ecpm[60000] ad_cpm[108000] ee_ratio[0.5556] ee_fc_label[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # 重新计算ee_fc_ratio
        exp_str = "[bes_fc_support] before limit cur adv[111], bid_type[3], ee_fc_label[2] "\
                "ee_ratio[0.166667] ee_fc_ratio[0.100000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_fc_support] before limit cur adv[211], bid_type[3], ee_fc_label[2] "\
                "ee_ratio[0.555556] ee_fc_ratio[0.333333]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_6(self):
        """
        1.透传fc_ratio, 根据测试标记, 最终落点和透传各个字段
        2.bes_trunc_bid_by_bidtype插件的BesMaxbidTargetEcpmDict词表修改target_ecpm和ee_fc_ratio_min
        """
        ### 流量配置
        # 带价格标签
        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"beid","value":"111111" },' \
                             '{"key":"device_id", "value":"866111038940704" },' \
                             '{"key":"ori_fc_ratio", "value":"0.60"},' \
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
                "req_num_0":6,
                "passport":987654321,
                "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
                "general_trans_data":general_trans_data,
                "shown_info":"",
                "req_print":"wadptid:555555511118888; wuid:wiaui_1309841333_7833; \
                        wosid:1; wbwsver:IE_explorer; wosver:windows; \
                        wbwsid:800; wpt:2; cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        confdict = {
            "DYNC_enable_mt_comp_level_into_afdbes":"1",
            "DYNC_bes_bidding_ee_v1":"1",
            "DYNC_bes_bidding_ee_v1_test":"1",
            "DYNC_enable_raise_max_bid": "1",
            "DYNC_enable_target_ecpm": "1",
            "DYNC_enable_ee_fc_als_normal": "1",
            "DYNC_bididing_fc_ratio_adjust": "1",
            "DYNC_get_enetity_id_from_proxy":"1",
            "DYNC_bes_adv_adcpm_ratio_switch":"1",
            "DYNC_enable_adcpm_flow_type":"1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.ee_fc_ratio_min", 0.70)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.ee_fc_ratio_max", 2.0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=smart_bid]."\
                "plugin_desc[plugin_name=bes_trunc_bid_by_bidtype].alive", 1)

        ### 广告
        ###### 广告桩
        feedbsdata = FeedAsFeedProxyStubData()
        update = [\
            ### ocpc广告(老boost广告 & 刷次扶持广告)
            {"idea_id":111, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":11111111, "plan_id": 111, "unit_id": 111, "entity_id": 10001,
                "winfo_id": 111, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
            "general_trans_info":{\
                    "bes_boost_info": {"bes_boost_id": 28416, "bes_boost_type": 8,
                        "bes_boost_target_budget": 80000, "bes_boost_spend_budget": 50000,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & 补余被退场)
            {"idea_id":211, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":21111111, "plan_id": 211, "unit_id": 211, "entity_id": 10002,
                "winfo_id": 211, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 54016, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-assitq筛选-查询key=unitid & mining_type)
            {"idea_id":311, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":31111111, "plan_id": 311, "unit_id": 311, "entity_id": 10003,
                "winfo_id": 311, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 79616, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-deeproiq筛选-查询key=userid & mining_type)
            {"idea_id":411, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":41111111, "plan_id": 411, "unit_id":411, "entity_id": 10004,
                "winfo_id": 411, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 105216, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(mvp补余/已填充广告-roiq筛选-查询key=unitid)
            {"idea_id":511, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":51111111, "plan_id": 511, "unit_id": 511, "entity_id": 10005,
                "winfo_id": 511, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000},
            ### ocpc广告(mvp补余/已填充广告-ctrq筛选-查询key=userid)
            {"idea_id":611, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":61111111, "plan_id": 611, "unit_id": 611, "entity_id": 10006,
                "winfo_id": 611, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000},
            ### ocpc广告(冷启动广告 & 补余广告-被退场)
            {"idea_id":711, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":71111111, "plan_id": 711, "unit_id": 711, "entity_id": 10007,
                "winfo_id": 711, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 182016, "bes_boost_type": 8,
                            "bes_boost_target_budget": 80000, "bes_boost_spend_budget": 50000,
                            "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### cpc广告(冷启动广告扶持)
            {"idea_id":811, "bid":30, "ad_type":188, "bid_type": 1, "entity_id": 10008,
                "user_id":81111111, "plan_id": 811, "unit_id": 811,
                "winfo_id": 811, "match_type": 0, "mining_type": 0},
            ### cpc广告(普通广告，预计top1)
            {"idea_id":911, "bid":32, "ad_type":188, "bid_type": 1, "entity_id": 10009,
                "user_id":91111111, "plan_id": 911, "unit_id": 911,
                "winfo_id": 911, "match_type": 0, "mining_type": 0},]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        ### gfp一价配置词表
        bes_generalized_first_price_dict = BesGeneralizedFirstPriceDict()
        bes_generalized_first_price_dict.append(**{"cmatch": 700, "app_sid": "1288_appsid", \
                "tu":"1288_tu", "cpx_price_ratio": 0.9})
        self.t.feedas.setReloadFile(BesGeneralizedFirstPriceDict, bes_generalized_first_price_dict)

        bes_adv_adcpm_ratio = BesAdvAdcpmRatio()
        bes_adv_adcpm_ratio.append(**{"app_sid":"1288_appsid",
            "tu":"*", "ad_cpm_ratio":0.6})
        self.t.feedas.setReloadFile(BesAdvAdcpmRatio, bes_adv_adcpm_ratio)

        ### BesMaxbidTargetEcpmDict
        bes_max_bid_target_ecpm_dict = BesMaxbidTargetEcpmDict()
        bes_max_bid_target_ecpm_dict.append(**{"user_id": 11111111, "media_key": "700", "maxbid": 10, 
                "target_ecpm": 10000, "ee_fc_ratio_min": 0.3})
        bes_max_bid_target_ecpm_dict.append(**{"user_id": 21111111, "media_key": "700", "maxbid": 10, 
                "target_ecpm": 60000, "ee_fc_ratio_min": 0.3})
        self.t.feedas.setReloadFile(BesMaxbidTargetEcpmDict, bes_max_bid_target_ecpm_dict)

        ### BesMaxbidTargetEcpmDict
        bes_target_ecpm_adjust_dict = BesTargetEcpmAdjustDict()
        bes_target_ecpm_adjust_dict.append(**{"cmatch": 700, "appsid": "1288_appsid", "tu": "*", "maxbid": 8, 
                "target_ecpm": 10000, "ee_fc_ratio_min": 0.3})
        self.t.feedas.setReloadFile(BesTargetEcpmAdjustDict, bes_target_ecpm_adjust_dict)

        ### BesEntityUseridWhiteList
        bes_entity_userid_whitelist = BesEntityUseridWhiteList()
        bes_entity_userid_whitelist.append(**{"entity_id": 10001, "user_id": "11111111"})
        bes_entity_userid_whitelist.append(**{"entity_id": 21111111, "user_id": "7654321"})
        self.t.feedas.setReloadFile(BesEntityUseridWhiteList, bes_entity_userid_whitelist)

        ###### ctrq
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":111, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":211, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":311, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":411, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":511, "ctrq":40000})
        idea_ctrq_dict.append(**{"idea_id":611, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":711, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":811, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":911, "ctrq":10000})
        self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)

        ### roiq
        results = [\
                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.004, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.004, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.004, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},]
        self.t.new_predictor_stub.setFeedBesRoiqData(results)

        

        ### 发送请求
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "[bes_trunc_bid_by_bidtype] adv[11111111], entity_id[10001] hit BesEntityUseridWhiteList,"\
                " no need adjust max bid in bididing_fc_ratio_adjust"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


        # bes_trunc_bid_by_bidtype插件
        exp_str = "adv[21111111] cmatch[700] keep bid unchange, hit_raise_maxbid_flag[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "adv[81111111] cmatch[700] Truncate before_bid[27] to new_bid[8], hit_raise_maxbid_flag[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[91111111] cmatch[700] Truncate before_bid[28] to new_bid[8], hit_raise_maxbid_flag[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # # seek in BesMaxbidTargetEcpmDict
        exp_str = "[bes_fc_support] adv[21111111] target_ecpm[10000] ad_cpm[36000] ee_ratio[0.2778] ee_fc_label[2]"\
                " in bididing_fc_ratio_adjust"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_mtcomp_retreat_eefc(self):
        """
        mtcomp_retreat_eefc
        """
        ### 流量配置
        # 带价格标签
        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"beid","value":"111111" },' \
                             '{"key":"device_id", "value":"866111038940704" },' \
                             '{"key":"ori_fc_ratio", "value":"0.60"},' \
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
                "req_num_0":6,
                "passport":987654321,
                "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
                "general_trans_data":general_trans_data,
                "shown_info":"",
                "req_print":"wadptid:555555511118888; wuid:wiaui_1309841333_7833; \
                        wosid:1; wbwsver:IE_explorer; wosver:windows; \
                        wbwsid:800; wpt:2; cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        confdict = {
            "DYNC_enable_mt_comp_level_into_afdbes":"1",
            "DYNC_bes_bidding_ee_v1":"1",
            "DYNC_bes_bidding_ee_v1_test":"1",
            "DYNC_enable_raise_max_bid": "1",
            "DYNC_enable_ee_fc_als_normal": "1",
            "DYNC_bes_mtcomp_retreat_eefc_limit": "1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.ee_fc_ratio_min", 0.70)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.ee_fc_ratio_max", 2.0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=smart_bid]."\
                "plugin_desc[plugin_name=bes_trunc_bid_by_bidtype].alive", 1)

        ### 广告
        ###### 广告桩
        feedbsdata = FeedAsFeedProxyStubData()
        update = [\
            ### ocpc广告(老boost广告 & 刷次扶持广告)
            {"idea_id":111, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":11111111, "plan_id": 111, "unit_id": 111,
                "winfo_id": 111, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
            "general_trans_info":{\
                    "bes_boost_info": {"bes_boost_id": 28416, "bes_boost_type": 8,
                        "bes_boost_target_budget": 80000, "bes_boost_spend_budget": 50000,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & 补余被退场)
            {"idea_id":211, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":21111111, "plan_id": 211, "unit_id": 211,
                "winfo_id": 211, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 54016, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-assitq筛选-查询key=unitid & mining_type)
            {"idea_id":311, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":31111111, "plan_id": 311, "unit_id": 311,
                "winfo_id": 311, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 79616, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-deeproiq筛选-查询key=userid & mining_type)
            {"idea_id":411, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":41111111, "plan_id": 411, "unit_id":411,
                "winfo_id": 411, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 105216, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(mvp补余/已填充广告-roiq筛选-查询key=unitid)
            {"idea_id":511, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":51111111, "plan_id": 511, "unit_id": 511,
                "winfo_id": 511, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000},
            ### ocpc广告(mvp补余/已填充广告-ctrq筛选-查询key=userid)
            {"idea_id":611, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":61111111, "plan_id": 611, "unit_id": 611,
                "winfo_id": 611, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000},
            ### ocpc广告(冷启动广告 & 补余广告-被退场)
            {"idea_id":711, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":71111111, "plan_id": 711, "unit_id": 711,
                "winfo_id": 711, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 182016, "bes_boost_type": 8,
                            "bes_boost_target_budget": 80000, "bes_boost_spend_budget": 50000,
                            "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### cpc广告(冷启动广告扶持)
            {"idea_id":811, "bid":30, "ad_type":188, "bid_type": 1,
                "user_id":81111111, "plan_id": 811, "unit_id": 811,
                "winfo_id": 811, "match_type": 0, "mining_type": 0},
            ### cpc广告(普通广告，预计top1)
            {"idea_id":911, "bid":32, "ad_type":188, "bid_type": 1,
                "user_id":91111111, "plan_id": 911, "unit_id": 911,
                "winfo_id": 911, "match_type": 0, "mining_type": 0},]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        ### gfp一价配置词表
        bes_generalized_first_price_dict = BesGeneralizedFirstPriceDict()
        bes_generalized_first_price_dict.append(**{"cmatch": 700, "app_sid": "1288_appsid", \
                "tu":"1288_tu", "cpx_price_ratio": 0.9})
        self.t.feedas.setReloadFile(BesGeneralizedFirstPriceDict, bes_generalized_first_price_dict)

        ### BesMaxbidTargetEcpmDict
        bes_max_bid_target_ecpm_dict = BesMaxbidTargetEcpmDict()
        bes_max_bid_target_ecpm_dict.append(**{"user_id": 11111111, "media_key": "700", "maxbid": 10, 
                "target_ecpm": 10000, "ee_fc_ratio_min": 0.3})
        bes_max_bid_target_ecpm_dict.append(**{"user_id": 21111111, "media_key": "700", "maxbid": 10, 
                "target_ecpm": 60000, "ee_fc_ratio_min": 0.3})
        self.t.feedas.setReloadFile(BesMaxbidTargetEcpmDict, bes_max_bid_target_ecpm_dict)
        
        bes_mtcomp_retreat_dict = BesMtCompRetreatEEFcDict()
        bes_mtcomp_retreat_dict.append(**{"comp_level": 0, "flow": "1288_tu", "ee_ratio_limit": 1.2})
        bes_mtcomp_retreat_dict.append(**{"comp_level": 1, "flow": "1288_tu", "ee_ratio_limit": 1.3})
        bes_mtcomp_retreat_dict.append(**{"comp_level": 2, "flow": "1288_tu", "ee_ratio_limit": 1.4})
        bes_mtcomp_retreat_dict.append(**{"comp_level": 3, "flow": "1288_tu", "ee_ratio_limit": 1.5})
        self.t.feedas.setReloadFile(BesMtCompRetreatEEFcDict, bes_mtcomp_retreat_dict)

        ###### ctrq
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":111, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":211, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":311, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":411, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":511, "ctrq":40000})
        idea_ctrq_dict.append(**{"idea_id":611, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":711, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":811, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":911, "ctrq":10000})
        self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)

        ### roiq
        results = [\
                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.004, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.004, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.004, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},]
        self.t.new_predictor_stub.setFeedBesRoiqData(results)

        

        ### 发送请求
        self.t.feedas.restart()
        self.t.tester.sendReq()

        # 解析上游透传字段
        exp_str = "[bes_fc_support] cur adv[211] mt_comp_level[0] tu[1288_tu] search for limits."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "[bes_fc_support] cur adv[211] mt_comp_level[0] tu[1288_tu] hit mtcomp_eefc_dict limit[1.200000]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "[bes_fc_support] cur adv[211] limit ee_ratio[1.100000] from old[1.100000] with limit[1.200000]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
