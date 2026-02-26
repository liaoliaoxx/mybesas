#!/usr/bin/env python
# -*- coding: utf-8 -*-
"""
@author: fanxiaoyu01
@copyright: Baidu Inc
@date: 2024.01
"""
from lib.feedasmodule.feedas_import import *

class TestBesWinqSupport(FeedAsCase):
    """
    TestBesWinqSupport
    """
    OWNER = "fanxiaoyu01"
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
                "DYNC_enable_print_crowd_bid_info_to_asplog": "1",
                "DYNC_enable_bes_deviceid_pv_group": "1",
                "DYNC_add_adx_trans": "1",
                "DYNC_notice_add_tu_appsid_fix": "1",
                "DYNC_asp_bes_level":1,
                "DYNC_bes_mingtou_adjust_ratio":"1",
                "DYNC_enable_bes_ctrq_adjust":"1",
                "DYNC_feedproxy_switch": "1",
                "DYNC_stra_arch_merge_dnnbesq": "1",
                "DYNC_enable_redis_cluster": "1",
                "DYNC_record_mining_type_list": "0",
                "DYNC_enable_multi_miningtypes_asplog": "1",
                "DYNC_enable_bid_trace": "1",
                "DYNC_enable_adcpm_ratio_traced": "1",
                "DYNC_enable_bes_winq_request": "1",
                "DYNC_enable_winq_info_asp":"1",
                "DYNC_enable_coef_winq_asp":"1",
                "DYNC_enable_winq_stra_profit":"1",
                "DYNC_enable_max_winq":"1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        # 基础流量配置
        general_trans_data = '{"data_type":"feedas",' \
                        '"trans_info_list":[{"key":"beid","value":"111111" },' \
                        '{"key":"refresh_state","value":"2"},' \
                        '{"key":"refresh_count","value":"5"},' \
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
                        wbwsid:800; wpt:2; cuid:A377367517B4C7570DE8A5B1EB191DD2",
        "adx_req_trans":"{\"id\":\"123\",\"adslot\":[ \
                {\"adinfo\":{\"context\":{\"mediumGroup\":11, \"sceneGroup\":1111}}}, \
                {\"adinfo\":{\"context\":{\"mediumGroup\":22, \"sceneGroup\":2222}}}, \
                {\"adinfo\":{\"context\":{\"mediumGroup\":33, \"sceneGroup\":3333}}}, \
                {\"adinfo\":{\"context\":{\"mediumGroup\":44, \"sceneGroup\":4444}}}, \
                {\"adinfo\":{\"context\":{\"mediumGroup\":55, \"sceneGroup\":5555}}} \
        ]}"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)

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
        self.t.feedas.setGflag("enable_redis_cluster", "yes")
        self.t.feedas.ModifyConfByCfmod("global_params", "redis_cluster_process_expect_run_time", 2)
        self.t.feedas.InsertConfByCfmod("modules", "[phase[4].@module]")
        self.t.feedas.InsertConfByCfmod(
                "modules", "phase[4].module[-1].identifier", "RedisClusterProcessModule")

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
        "gid_conf[gid=43].stra_desc[name=data_prepare].plugin_desc[" + \
        "plugin_name=interact_with_predictor].alive", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
        "gid_conf[gid=43].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_status_new].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
        "gid_conf[gid=43].stra_desc[name=data_prepare].plugin_desc[plugin_name=send_predictor_async].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
        "gid_conf[gid=43].stra_desc[name=data_prepare]" \
                ".plugin_desc[plugin_name=recv_predictor_async_new].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
        "gid_conf[gid=43].stra_desc[name=smart_bid]."\
        "plugin_desc[plugin_name=bes_ocpc_shallow_bid].alive", 1)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].product_type", "5")
        self.t.feedas.ModifyConfByCfmod("bes_level_strategy",
        "bes_level_stra_desc[strategy_tag=2].ignore_downstream_params.ignore_feeddnnbesq", 0)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
        "new_predict_phases[phase_name=unified_predict_phase].models[model_name=feeddnnbesq].enabled", 1)

        # 获取兴趣 兴趣门槛
        confdict = {
                "DYNC_set_bda_nodiaff_dtime": "1",
                "DYNC_use_goldengate_interest": "1",
                "DYNC_enable_filter_interest_source": "0",
                "DYNC_enable_print_new_interests_num": "1"
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("global_params", "interest_id_max_num", "12")
        self.t.feedas.ModifyConfByCfmod("global_params", "firm_accurate_search_mining", \
                "109,119,116,200,202,204,192,111")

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
                "gid_conf[gid=43].stra_desc[name=price]." \
                "plugin_desc[plugin_name=bes_compet_vivo_boost].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]." \
                "plugin_desc[plugin_name=bes_winq_extract].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]." \
                "plugin_desc[plugin_name=bes_winq_support].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]." \
                "plugin_desc[plugin_name=bes_adcpm_ratio_exit].alive", 1)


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
        
        str = "gid_conf[gid=43].stra_desc[name=data_prepare]"
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
        str + ".plugin_desc[plugin_name=set_status_before_predictor].alive", 1) 
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
                str + ".plugin_desc[plugin_name=set_status].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
                str + ".plugin_desc[plugin_name=set_status_new].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
                str + ".plugin_desc[plugin_name=ocpx_process_post_predictor].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
                str + ".plugin_desc[plugin_name=interact_with_xbox].alive", 1)
        
        str_2 = "gid_conf[gid=43].stra_desc[name=smart_bid]"
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                str_2 + ".plugin_desc[plugin_name=ocpc_bid].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                str_2 + ".plugin_desc[plugin_name=ocpc_deeproiq_bid].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                str_2 + ".plugin_desc[plugin_name=ocpc_deeproiq_bid].plugin_params.ocpc_deep_right_slope", 1.0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                str_2 + ".plugin_desc[plugin_name=ocpc_deeproiq_bid].plugin_params.ocpc_deep_left_slope", 1.1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                str_2 + ".plugin_desc[plugin_name=ocpc_deeproiq_bid].plugin_params.ocpc_deep_bid_ratio_max", 1.9)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                str_2 + ".plugin_desc[plugin_name=ocpc_deeproiq_bid].plugin_params.ocpc_deep_bid_ratio_min", 0.5)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                str_2 + ".plugin_desc[plugin_name=besroiq_smart_bid].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                str_2 + ".plugin_desc[plugin_name=ocpc_deep_obid_pk].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                str + ".plugin_desc[plugin_name=send_predictor_async].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                str + ".plugin_desc[plugin_name=interact_with_predictor].alive", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                str + ".plugin_desc[plugin_name=recv_predictor_async_new].alive", 1)
        
        str_3 = "new_predict_phases[phase_name=unified_predict_phase]"
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                str_3 + ".models[model_name=feedbesroiq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                str_3 + ".models[model_name=feedroiq_deep_general].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                str_3 + ".models[model_name=bes_deeproiq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                str_3 + ".models[model_name=bes_deeproiq].recv_priority", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                str_3 + ".models[model_name=bes_paydeeproiq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                str_3 + ".models[model_name=bes_rawdeeproiq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                str_3 + ".models[model_name=bes_remaindeeproiq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                str_3 + ".models[model_name=bes_winq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                str_3 + ".models[model_name=bes_winq_adx].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_srcids", "1249,1250")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_deep_transtypes", "25,26")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedroiq_deep_general_srcids", "1249,1250")
        self.t.feedas.ModifyConfByCfmod("global_params", "deep_general_transtypes", "25,26")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_bes_levels", "0,1,2,3,4,5,6,7")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_paydeeproiq_srcids", "1249,1250")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_paydeeproiq_deep_transtypes", "999999")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_paydeeproiq_bes_levels", "0,1,2,3,4,5,6,7")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_paydeeproiq_ftypes", "4")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_rawdeeproiq_srcids", "1249,1250")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_rawdeeproiq_deep_transtypes", "28")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_rawdeeproiq_bes_levels", "0,1,2,3,4,5,6,7")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_rawdeeproiq_ftypes", "4")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_clickdeeproiq_srcids", "1249,1250,1251")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_clickdeeproiq_deep_transtypes", "27,28")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_clickdeeproiq_bes_levels", "0,1,2,3,4,5,6,7")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_clickdeeproiq_ftypes", "4")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_clickrawdeeproiq_srcids", "1249,1250,1251")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_clickrawdeeproiq_bes_levels", "0,1,2,3,4,5,6,7")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_clickrawdeeproiq_deep_transtypes", "27,28")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_clickrawdeeproiq_ftypes", "4")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_remaindeeproiq_srcids", "1249,1250,1251")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_remaindeeproiq_bes_levels", "0,1,2,3,4,5,6,7")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_remaindeeproiq_ftypes", "4")

    
    def test_winq_support(self):
        """
        cmatch*appsid*userid
        """
        ### 开关
        confdict = {\
                "DYNC_bes_compet_boost_abcs": "1",
                "DYNC_enable_bes_compet_vivo_log": "1",
                "DYNC_enable_print_crowd_bid_info_to_asplog": "1",
                "DYNC_bes_shop_increase_ratio": "1",
                "DYNC_increase_ratios_into_simu_log": "1",
                "DYNC_increase_ratio_into_proxy": "1",
                "DYNC_bes_close_personal_mode": "1",
                "DYNC_add_adx_trans": "1",
                "DYNC_enable_adx_media_attribute": "1",
                "DYNC_enable_as_fill_apk_name": "1",
                "DYNC_enable_apk_name_pv_filter": "1",
                "DYNC_enable_bes_mvp_budget": "1",
                "DYNC_enable_winq_list":"1",
                "DYNC_component_mt": 1,
                "DYNC_add_bes_cache": 1,
                "DYNC_fix_qimao_cache": 1,
                "DYNC_enable_redis": 1,
                "DYNC_notice_add_tu_appsid_fix": 1,
                "DYNC_add_litesearch_redis_module": 1,
                "DYNC_enable_check_bes_request_feeddnnbesq_status": 1,
                "DYNC_enable_add_bes_orig_ctrq_to_asp_log": 1,
                "DYNC_enable_cache_with_bs_roiq":1,
                "DYNC_ctcvrq_value_from_bs":1,
                "DYNC_enable_bes_remaindeeproiq_framework":1,
                "DYNC_enable_bes_winq_request":1,
                "DYNC_enable_winq_info_asp":"1",
                "DYNC_enable_coef_winq_asp":"1"
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models", "new_predict_phases[phase_name=unified_p" \
                "redict_phase].models[model_name=feedasq].enabled", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_clear_user_lbs_feature", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_get_crowdpackage_appinfo", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_cuid_visit_mode", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_record_visit_mode", "1")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
            "gid_conf[gid=43].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_q_info_from_cache].alive", 1)
        

        # imas_tester
        appinfo = "[{'score':'0.0','id':'fa21c9b05ac4aac953c2912e5c1f6a90'}," \
                    "{'score':'0.0','id':'64680f396de48bfc4e97367589838288'}]"
        crowd_package_ids = "['1134065','1167717']"
        increase_ratios = "['com.kuaishou.nebula:2.00000','com.smile.gifmaker:3.00000']"
        mt_group = "[{'mt':'16515','size_group':[{'width':'640','height':'320'}]}]"
        confdict_1 = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":3,
            "req_print":"cuid:A377367517B4C7570DE8A5B1EB191DD2;",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"mt_group\", \"value\":\"%s\"},"
                "{\"key\":\"fenrun_1288\", \"value_list\":["
                    "{\"key\": \"tu\", \"value\": \"1288_tu\"},"
                    "{\"key\": \"app_sid\", \"value\": \"1288_appsid\"}]},"
                "{\"key\":\"pic_width\",\"value\":\"1280\"},"
                "{\"key\":\"pic_height\", \"value\":\"720\"},"
                "{\"key\":\"video_vid\",\"value\":\"88888888\"},"
                "{\"key\":\"dislike_no_dsp\",\"value\":\"1\"},"
                "{\"key\":\"video_time_length\",\"value\":\"200\"},"
                "{\"key\":\"cmode\",\"value\":\"0\"},"
                "{\"key\":\"privacy_auth\",\"value\":\"2\"},"
                "{\"key\":\"crowdStatus\",\"value\":\"1\"},"
                "{\"key\":\"increase_ratios\",\"value\":\"%s\"},"
                "{\"key\":\"crowdPackageIds\",\"value\":\"%s\"},"
                "{\"key\":\"appInfo\",\"value\":\"%s\"}]}" % (mt_group, increase_ratios, crowd_package_ids, appinfo)
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict_1)

        bes_winq_xbox_data = [
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"100"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"200"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"300"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"4"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"5"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"6"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"7"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"8"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"9"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"10"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"11"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"12"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"13"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"14"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"15"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"16"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"17"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"18"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"19"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"20"
                }
            },
        ]


        for i in range(265):
            bes_winq_xbox_data = bes_winq_xbox_data + [ {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"100"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"200"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"300"
                }
            }]
            for m in range(1, 3):
                bes_winq_xbox_data = bes_winq_xbox_data + [ {
                        "status":"0",
                        "result_status":"0",
                        "result":{
                        "weight_lr_person":str(m + i * 2)
                        }
                } ]


        mapperdata1 = FeedAsXboxStubData()
        mapperdata1.setBesWinqAwareXbox_MapperData(len(bes_winq_xbox_data), bes_winq_xbox_data)
        self.t.xboxstub.setMapper(mapperdata1)

        results_winq = [{"instance_error_no": 0, "instance_results": \
            [{"q_error_no": 0, "q_name": "bes_winq", "q": 0.007777, "pv": 1, "is_pv_conf": False}]}]
        # set deeproiq general
        results_general = [{"instance_error_no": 0, "instance_results": \
            [{"q_error_no": 0, "q_name": "feedroiq_deep_general", "q": 0.008888, "pv": 1, "is_pv_conf": False}]}]

        self.t.new_predictor_stub.setFeedRoiqDeepGeneralData(results_general)
        self.t.new_predictor_stub.setBesWinqData(results_winq)


        ### 广告
        ###### 广告桩
        feedbsdata = FeedAsFeedProxyStubData()
        update = [\
            ### ocpc广告
            {"idea_id":111, "unit_id":111, "plan_id":111, "user_id":111, \
                    "match_type": 0, "mining_type": 22, \
                    "bid":4200, "bid_type":1, "q_value":100000, "ocpc_level":2, "ocpc_bid":10000, \
                    "trans_type":4, "ad_lib_src":4, "roi_q_value":8000, \
                    "general_trans_info":{"trans_id":1, "is_ocpc_deep":True, \
                    "deep_trans_type":27, "deep_ocpc_bid":40000}}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        
        ### 词表
        bes_winq_support_dict = BesWinqSupportDict()
        bes_winq_support_dict.append(**{"dim": 1, "adv_key":"111", "media_key": "1288_tu", 
            "boost_winq_info":"[\t1\t150000000\t1.1\t1.2\t10\t]"})
        bes_winq_support_dict.append(**{"dim": 4, "adv_key":"*", "media_key": "1288_tu", 
            "boost_winq_info":"[\t1\t150000000\t1.1\t1.2\t10\t]"})
        bes_winq_support_dict.append(**{"dim": 5, "adv_key":"*", "media_key": "1288_appsid", 
            "boost_winq_info":"[\t1\t150000000\t1.1\t1.2\t10\t]"})
        bes_winq_support_dict.append(**{"dim": 6, "adv_key":"*", "media_key": "700", 
            "boost_winq_info":"[\t1\t150000000\t1.1\t1.2\t10\t]"})
        self.t.feedas.setReloadFile(BesWinqSupportDict, bes_winq_support_dict)
        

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

        exp_str = "[bes_winq_handler] adv[111] winq[7777]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


        ##### 测试bes_winq_extract插件
        exp_str = "[bes_winq_extract] adv[111] origin_winq[7777]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_extract] adv[111] ori_cpm is [15000000], coefficient is [1.100000], "\
                "tmp_ad_cpm is [16500002.000000], find bes_ecpm_bucket[267], ori_winq is [0.007777], "\
                "winq_aware_weight is [1.616211], new_winq is [0.037958]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "[bes_winq_extract] adv[111] ori_cpm is [15000000], coefficient is [2.100000], "\
                "tmp_ad_cpm is [31500002.000000], find bes_ecpm_bucket[268], ori_winq is [0.007777], "\
                "winq_aware_weight is [1.620117], new_winq is [0.038101]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_extract] winq_base set: adv[111] set winq_base[37958]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_extract] winq_list seek: adv[111] coefficient[1.00], winq_aware[37958]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_extract] winq_list seek: adv[111] coefficient[2.10], winq_aware[38101]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


        ##### 测试bes_winq_support插件
        exp_str = "[bes_winq_support] [before_filter] adv_top1[111] winq_list_size[26], winq_base[37958], "\
                "ad_cpm[15000000], cmatch[700], appsid[1288_appsid], tu[1288_tu]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_support] adv_top1[111] winq_list_size[26], winq_base[37958], ad_cpm[15000000], "\
                "cmatch[700], appsid[1288_appsid], tu[1288_tu]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "adv[111] winq_base[37958], coefficient[1.60], winq[38101], winq_lever[238], winq_thr[10] "\
                "so set max_coeffcient[1.60], max_winq[38101], winq_max_coef_flag[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_support] adv[111] max_coeffcient[1.60], and set adcpm_ratio[1.10] and price_ratio[1.20]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_support] adv[111] price[30], and ad_cpm_ratio[1.0000] before multiple"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_support] adv[111] price[36], and ad_cpm_ratio[1.1000] after multiple "\
                "with adcpm_ratio[1.10] and price_ratio[1.20]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_extract] adv[111] coef_winq"\
            "[0.50_27320_0.60_29141_0.70_31080_0.80_33269_0.90_35472_1.00_37958_1.10_37958_1.20_37958_1.30_37958_"\
            "1.40_37958_1.50_37958_1.60_38101_1.70_38101_1.80_38101_1.90_38101_2.00_38101_2.10_38101_2.20_38101_"\
            "2.30_38101_2.40_38101_2.50_38101_2.60_38101_2.70_38101_2.80_38101_2.90_38101_3.00_38101]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def test_winq_support_1(self):
        """
        cmatch*appsid*userid
        """
        ### 开关
        confdict = {\
                "DYNC_bes_compet_boost_abcs": "1",
                "DYNC_enable_bes_compet_vivo_log": "1",
                "DYNC_enable_print_crowd_bid_info_to_asplog": "1",
                "DYNC_bes_shop_increase_ratio": "1",
                "DYNC_increase_ratios_into_simu_log": "1",
                "DYNC_increase_ratio_into_proxy": "1",
                "DYNC_bes_close_personal_mode": "1",
                "DYNC_add_adx_trans": "1",
                "DYNC_enable_adx_media_attribute": "1",
                "DYNC_enable_as_fill_apk_name": "1",
                "DYNC_enable_apk_name_pv_filter": "1",
                "DYNC_enable_bes_mvp_budget": "1",
                "DYNC_enable_winq_list":"1",
                "DYNC_component_mt": 1,
                "DYNC_add_bes_cache": 1,
                "DYNC_fix_qimao_cache": 1,
                "DYNC_enable_redis": 1,
                "DYNC_notice_add_tu_appsid_fix": 1,
                "DYNC_add_litesearch_redis_module": 1,
                "DYNC_enable_check_bes_request_feeddnnbesq_status": 1,
                "DYNC_enable_add_bes_orig_ctrq_to_asp_log": 1,
                "DYNC_enable_cache_with_bs_roiq":1,
                "DYNC_ctcvrq_value_from_bs":1,
                "DYNC_enable_bes_remaindeeproiq_framework":1,
                "DYNC_enable_bes_winq_request":1
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models", "new_predict_phases[phase_name=unified_p" \
                "redict_phase].models[model_name=feedasq].enabled", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_clear_user_lbs_feature", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_get_crowdpackage_appinfo", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_cuid_visit_mode", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_record_visit_mode", "1")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
            "gid_conf[gid=43].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_q_info_from_cache].alive", 1)
        

        # imas_tester
        appinfo = "[{'score':'0.0','id':'fa21c9b05ac4aac953c2912e5c1f6a90'}," \
                    "{'score':'0.0','id':'64680f396de48bfc4e97367589838288'}]"
        crowd_package_ids = "['1134065','1167717']"
        increase_ratios = "['com.kuaishou.nebula:2.00000','com.smile.gifmaker:3.00000']"
        mt_group = "[{'mt':'16515','size_group':[{'width':'640','height':'320'}]}]"
        confdict_1 = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":3,
            "req_print":"cuid:A377367517B4C7570DE8A5B1EB191DD2;",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"mt_group\", \"value\":\"%s\"},"
                "{\"key\":\"fenrun_1288\", \"value_list\":["
                    "{\"key\": \"tu\", \"value\": \"1288_tu\"},"
                    "{\"key\": \"app_sid\", \"value\": \"1288_appsid\"}]},"
                "{\"key\":\"pic_width\",\"value\":\"1280\"},"
                "{\"key\":\"pic_height\", \"value\":\"720\"},"
                "{\"key\":\"video_vid\",\"value\":\"88888888\"},"
                "{\"key\":\"dislike_no_dsp\",\"value\":\"1\"},"
                "{\"key\":\"video_time_length\",\"value\":\"200\"},"
                "{\"key\":\"cmode\",\"value\":\"0\"},"
                "{\"key\":\"privacy_auth\",\"value\":\"2\"},"
                "{\"key\":\"crowdStatus\",\"value\":\"1\"},"
                "{\"key\":\"increase_ratios\",\"value\":\"%s\"},"
                "{\"key\":\"crowdPackageIds\",\"value\":\"%s\"},"
                "{\"key\":\"appInfo\",\"value\":\"%s\"}]}" % (mt_group, increase_ratios, crowd_package_ids, appinfo)
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict_1)

        bes_winq_xbox_data = [
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"100"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"200"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"300"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"4"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"5"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"6"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"7"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"8"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"9"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"10"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"11"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"12"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"13"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"14"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"15"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"16"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"17"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"18"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"19"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"20"
                }
            },
        ]


        for i in range(265):
            bes_winq_xbox_data = bes_winq_xbox_data + [ {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"100"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"200"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"300"
                }
            }]
            for m in range(1, 3):
                bes_winq_xbox_data = bes_winq_xbox_data + [ {
                        "status":"0",
                        "result_status":"0",
                        "result":{
                        "weight_lr_person":str(m + i * 2)
                        }
                } ]


        mapperdata1 = FeedAsXboxStubData()
        mapperdata1.setBesWinqAwareXbox_MapperData(len(bes_winq_xbox_data), bes_winq_xbox_data)
        self.t.xboxstub.setMapper(mapperdata1)

        results_winq = [{"instance_error_no": 0, "instance_results": \
            [{"q_error_no": 0, "q_name": "bes_winq", "q": 0.007777, "pv": 1, "is_pv_conf": False}]}]
        # set deeproiq general
        results_general = [{"instance_error_no": 0, "instance_results": \
            [{"q_error_no": 0, "q_name": "feedroiq_deep_general", "q": 0.008888, "pv": 1, "is_pv_conf": False}]}]

        self.t.new_predictor_stub.setFeedRoiqDeepGeneralData(results_general)
        self.t.new_predictor_stub.setBesWinqData(results_winq)


        ### 广告
        ###### 广告桩
        feedbsdata = FeedAsFeedProxyStubData()
        update = [\
            ### ocpc广告
            {"idea_id":111, "unit_id":111, "plan_id":111, "user_id":111, \
                    "match_type": 0, "mining_type": 22, \
                    "bid":4200, "bid_type":1, "q_value":100000, "ocpc_level":2, "ocpc_bid":10000, \
                    "trans_type":4, "ad_lib_src":4, "roi_q_value":8000, \
                    "general_trans_info":{"trans_id":1, "is_ocpc_deep":True, \
                    "deep_trans_type":27, "deep_ocpc_bid":40000}}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        
        ### 词表
        bes_winq_support_dict = BesWinqSupportDict()
        bes_winq_support_dict.append(**{"dim": 1, "adv_key":"111", "media_key": "1288_tu", 
            "boost_winq_info":"[\t1\t150000000\t1.3\t1.4\t10\t]"})
        bes_winq_support_dict.append(**{"dim": 4, "adv_key":"*", "media_key": "1288_tu", 
            "boost_winq_info":"[\t1\t150000000\t1.1\t1.2\t10\t]"})
        bes_winq_support_dict.append(**{"dim": 5, "adv_key":"*", "media_key": "1288_appsid", 
            "boost_winq_info":"[\t1\t150000000\t1.1\t1.2\t10\t]"})
        bes_winq_support_dict.append(**{"dim": 6, "adv_key":"*", "media_key": "700", 
            "boost_winq_info":"[\t1\t150000000\t1.1\t1.2\t10\t]"})
        self.t.feedas.setReloadFile(BesWinqSupportDict, bes_winq_support_dict)
        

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

        exp_str = "[bes_winq_handler] adv[111] winq[7777]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


        ##### 测试bes_winq_extract插件
        exp_str = "[bes_winq_extract] adv[111] origin_winq[7777]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_extract] adv[111] ori_cpm is [15000000], coefficient is [1.100000], "\
                "tmp_ad_cpm is [16500002.000000], find bes_ecpm_bucket[267], ori_winq is [0.007777], "\
                "winq_aware_weight is [1.616211], new_winq is [0.037958]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "[bes_winq_extract] adv[111] ori_cpm is [15000000], coefficient is [2.100000], "\
                "tmp_ad_cpm is [31500002.000000], find bes_ecpm_bucket[268], ori_winq is [0.007777], "\
                "winq_aware_weight is [1.620117], new_winq is [0.038101]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_extract] winq_base set: adv[111] set winq_base[37958]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_extract] winq_list seek: adv[111] coefficient[1.00], winq_aware[37958]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_extract] winq_list seek: adv[111] coefficient[2.10], winq_aware[38101]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


        ##### 测试bes_winq_support插件
        exp_str = "[bes_winq_support] [before_filter] adv_top1[111] winq_list_size[26], winq_base[37958], "\
                "ad_cpm[15000000], cmatch[700], appsid[1288_appsid], tu[1288_tu]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_support] adv_top1[111] winq_list_size[26], winq_base[37958], ad_cpm[15000000], "\
                "cmatch[700], appsid[1288_appsid], tu[1288_tu]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "adv[111] winq_base[37958], coefficient[1.60], winq[38101], winq_lever[238], winq_thr[10] "\
                "so set max_coeffcient[1.60], max_winq[38101], winq_max_coef_flag[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_support] adv[111] max_coeffcient[1.60], and set adcpm_ratio[1.14] and price_ratio[1.40]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_support] adv[111] price[30], and ad_cpm_ratio[1.0000] before multiple"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_support] adv[111] price[42], and ad_cpm_ratio[1.1429] after multiple "\
                "with adcpm_ratio[1.14] and price_ratio[1.40]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))



    def test_winq_support_2(self):
        """
        cmatch*appsid*userid
        """
        ### 开关
        confdict = {\
                "DYNC_bes_compet_boost_abcs": "1",
                "DYNC_enable_bes_compet_vivo_log": "1",
                "DYNC_enable_print_crowd_bid_info_to_asplog": "1",
                "DYNC_bes_shop_increase_ratio": "1",
                "DYNC_increase_ratios_into_simu_log": "1",
                "DYNC_increase_ratio_into_proxy": "1",
                "DYNC_bes_close_personal_mode": "1",
                "DYNC_add_adx_trans": "1",
                "DYNC_enable_adx_media_attribute": "1",
                "DYNC_enable_as_fill_apk_name": "1",
                "DYNC_enable_apk_name_pv_filter": "1",
                "DYNC_enable_bes_mvp_budget": "1",
                "DYNC_enable_winq_list":"1",
                "DYNC_component_mt": 1,
                "DYNC_add_bes_cache": 1,
                "DYNC_fix_qimao_cache": 1,
                "DYNC_enable_redis": 1,
                "DYNC_notice_add_tu_appsid_fix": 1,
                "DYNC_add_litesearch_redis_module": 1,
                "DYNC_enable_check_bes_request_feeddnnbesq_status": 1,
                "DYNC_enable_add_bes_orig_ctrq_to_asp_log": 1,
                "DYNC_enable_cache_with_bs_roiq":1,
                "DYNC_ctcvrq_value_from_bs":1,
                "DYNC_enable_bes_remaindeeproiq_framework":1,
                "DYNC_enable_bes_winq_request":1
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models", "new_predict_phases[phase_name=unified_p" \
                "redict_phase].models[model_name=feedasq].enabled", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_clear_user_lbs_feature", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_get_crowdpackage_appinfo", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_cuid_visit_mode", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_record_visit_mode", "1")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
            "gid_conf[gid=43].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_q_info_from_cache].alive", 1)
        

        # imas_tester
        appinfo = "[{'score':'0.0','id':'fa21c9b05ac4aac953c2912e5c1f6a90'}," \
                    "{'score':'0.0','id':'64680f396de48bfc4e97367589838288'}]"
        crowd_package_ids = "['1134065','1167717']"
        increase_ratios = "['com.kuaishou.nebula:2.00000','com.smile.gifmaker:3.00000']"
        mt_group = "[{'mt':'16515','size_group':[{'width':'640','height':'320'}]}]"
        confdict_1 = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":3,
            "req_print":"cuid:A377367517B4C7570DE8A5B1EB191DD2;",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"mt_group\", \"value\":\"%s\"},"
                "{\"key\":\"fenrun_1288\", \"value_list\":["
                    "{\"key\": \"tu\", \"value\": \"1288_tu\"},"
                    "{\"key\": \"app_sid\", \"value\": \"1288_appsid\"}]},"
                "{\"key\":\"pic_width\",\"value\":\"1280\"},"
                "{\"key\":\"pic_height\", \"value\":\"720\"},"
                "{\"key\":\"video_vid\",\"value\":\"88888888\"},"
                "{\"key\":\"dislike_no_dsp\",\"value\":\"1\"},"
                "{\"key\":\"video_time_length\",\"value\":\"200\"},"
                "{\"key\":\"cmode\",\"value\":\"0\"},"
                "{\"key\":\"privacy_auth\",\"value\":\"2\"},"
                "{\"key\":\"crowdStatus\",\"value\":\"1\"},"
                "{\"key\":\"increase_ratios\",\"value\":\"%s\"},"
                "{\"key\":\"crowdPackageIds\",\"value\":\"%s\"},"
                "{\"key\":\"appInfo\",\"value\":\"%s\"}]}" % (mt_group, increase_ratios, crowd_package_ids, appinfo)
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict_1)

        bes_winq_xbox_data = [
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"100"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"200"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"300"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"4"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"5"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"6"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"7"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"8"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"9"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"10"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"11"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"12"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"13"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"14"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"15"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"16"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"17"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"18"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"19"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"20"
                }
            },
        ]


        for i in range(265):
            bes_winq_xbox_data = bes_winq_xbox_data + [ {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"100"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"200"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"300"
                }
            }]
            for m in range(1, 3):
                bes_winq_xbox_data = bes_winq_xbox_data + [ {
                        "status":"0",
                        "result_status":"0",
                        "result":{
                        "weight_lr_person":str(m + i * 2)
                        }
                } ]


        mapperdata1 = FeedAsXboxStubData()
        mapperdata1.setBesWinqAwareXbox_MapperData(len(bes_winq_xbox_data), bes_winq_xbox_data)
        self.t.xboxstub.setMapper(mapperdata1)

        results_winq = [{"instance_error_no": 0, "instance_results": \
            [{"q_error_no": 0, "q_name": "bes_winq", "q": 0.007777, "pv": 1, "is_pv_conf": False}]}]
        # set deeproiq general
        results_general = [{"instance_error_no": 0, "instance_results": \
            [{"q_error_no": 0, "q_name": "feedroiq_deep_general", "q": 0.008888, "pv": 1, "is_pv_conf": False}]}]

        self.t.new_predictor_stub.setFeedRoiqDeepGeneralData(results_general)
        self.t.new_predictor_stub.setBesWinqData(results_winq)


        ### 广告
        ###### 广告桩
        feedbsdata = FeedAsFeedProxyStubData()
        update = [\
            ### ocpc广告
            {"idea_id":111, "unit_id":111, "plan_id":111, "user_id":111, \
                    "match_type": 0, "mining_type": 22, \
                    "bid":4200, "bid_type":1, "q_value":100000, "ocpc_level":2, "ocpc_bid":10000, \
                    "trans_type":4, "ad_lib_src":4, "roi_q_value":8000, \
                    "general_trans_info":{"trans_id":1, "is_ocpc_deep":True, \
                    "deep_trans_type":27, "deep_ocpc_bid":40000}}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        
        ### 词表
        bes_winq_support_dict = BesWinqSupportDict()
        bes_winq_support_dict.append(**{"dim": 1, "adv_key":"111", "media_key": "1288_tu", 
            "boost_winq_info":"[\t1\t150000000\t1.4\t1.7\t10\t]"})
        bes_winq_support_dict.append(**{"dim": 4, "adv_key":"*", "media_key": "1288_tu", 
            "boost_winq_info":"[\t1\t150000000\t1.1\t1.2\t10\t]"})
        bes_winq_support_dict.append(**{"dim": 5, "adv_key":"*", "media_key": "1288_appsid", 
            "boost_winq_info":"[\t1\t150000000\t1.1\t1.2\t10\t]"})
        bes_winq_support_dict.append(**{"dim": 6, "adv_key":"*", "media_key": "700", 
            "boost_winq_info":"[\t1\t150000000\t1.1\t1.2\t10\t]"})
        self.t.feedas.setReloadFile(BesWinqSupportDict, bes_winq_support_dict)
        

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

        exp_str = "[bes_winq_handler] adv[111] winq[7777]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


        ##### 测试bes_winq_extract插件
        exp_str = "[bes_winq_extract] adv[111] origin_winq[7777]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_extract] adv[111] ori_cpm is [15000000], coefficient is [1.100000], "\
                "tmp_ad_cpm is [16500002.000000], find bes_ecpm_bucket[267], ori_winq is [0.007777], "\
                "winq_aware_weight is [1.616211], new_winq is [0.037958]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "[bes_winq_extract] adv[111] ori_cpm is [15000000], coefficient is [2.100000], "\
                "tmp_ad_cpm is [31500002.000000], find bes_ecpm_bucket[268], ori_winq is [0.007777], "\
                "winq_aware_weight is [1.620117], new_winq is [0.038101]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_extract] winq_base set: adv[111] set winq_base[37958]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_extract] winq_list seek: adv[111] coefficient[1.00], winq_aware[37958]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_extract] winq_list seek: adv[111] coefficient[2.10], winq_aware[38101]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


        ##### 测试bes_winq_support插件
        exp_str = "[bes_winq_support] [before_filter] adv_top1[111] winq_list_size[26], winq_base[37958], "\
                "ad_cpm[15000000], cmatch[700], appsid[1288_appsid], tu[1288_tu]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_support] adv_top1[111] winq_list_size[26], winq_base[37958], ad_cpm[15000000], "\
                "cmatch[700], appsid[1288_appsid], tu[1288_tu]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "adv[111] winq_base[37958], coefficient[1.60], winq[38101], winq_lever[238], winq_thr[10] "\
                "so set max_coeffcient[1.60], max_winq[38101], winq_max_coef_flag[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_support] adv[111] max_coeffcient[1.60], and set adcpm_ratio[1.00] and price_ratio[1.60]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_support] adv[111] price[30], and ad_cpm_ratio[1.0000] before multiple"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_support] adv[111] price[48], and ad_cpm_ratio[1.0000] after multiple "\
                "with adcpm_ratio[1.00] and price_ratio[1.60]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))



    def test_winq_support_adx(self):
        """
        cmatch*appsid*userid
        """
        ### 开关
        confdict = {\
                "DYNC_bes_compet_boost_abcs": "1",
                "DYNC_enable_bes_compet_vivo_log": "1",
                "DYNC_enable_print_crowd_bid_info_to_asplog": "1",
                "DYNC_bes_shop_increase_ratio": "1",
                "DYNC_increase_ratios_into_simu_log": "1",
                "DYNC_increase_ratio_into_proxy": "1",
                "DYNC_bes_close_personal_mode": "1",
                "DYNC_add_adx_trans": "1",
                "DYNC_enable_adx_media_attribute": "1",
                "DYNC_enable_as_fill_apk_name": "1",
                "DYNC_enable_apk_name_pv_filter": "1",
                "DYNC_enable_bes_mvp_budget": "1",
                "DYNC_enable_winq_list":"1",
                "DYNC_component_mt": 1,
                "DYNC_add_bes_cache": 1,
                "DYNC_fix_qimao_cache": 1,
                "DYNC_enable_redis": 1,
                "DYNC_notice_add_tu_appsid_fix": 1,
                "DYNC_add_litesearch_redis_module": 1,
                "DYNC_enable_check_bes_request_feeddnnbesq_status": 1,
                "DYNC_enable_add_bes_orig_ctrq_to_asp_log": 1,
                "DYNC_enable_cache_with_bs_roiq":1,
                "DYNC_ctcvrq_value_from_bs":1,
                "DYNC_enable_bes_remaindeeproiq_framework":1,
                "DYNC_enable_bes_winq_request":1,
                "DYNC_enable_winq_info_asp":"1",
                "DYNC_enable_coef_winq_asp":"1",
                "DYNC_enable_bes_winq_adx":"1"
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models", "new_predict_phases[phase_name=unified_p" \
                "redict_phase].models[model_name=feedasq].enabled", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_clear_user_lbs_feature", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_get_crowdpackage_appinfo", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_cuid_visit_mode", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_record_visit_mode", "1")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
            "gid_conf[gid=43].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_q_info_from_cache].alive", 1)
        

        # imas_tester
        appinfo = "[{'score':'0.0','id':'fa21c9b05ac4aac953c2912e5c1f6a90'}," \
                    "{'score':'0.0','id':'64680f396de48bfc4e97367589838288'}]"
        crowd_package_ids = "['1134065','1167717']"
        increase_ratios = "['com.kuaishou.nebula:2.00000','com.smile.gifmaker:3.00000']"
        mt_group = "[{'mt':'16515','size_group':[{'width':'640','height':'320'}]}]"
        confdict_1 = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":3,
            "req_print":"cuid:A377367517B4C7570DE8A5B1EB191DD2;",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"mt_group\", \"value\":\"%s\"},"
                "{\"key\":\"fenrun_1288\", \"value_list\":["
                    "{\"key\": \"tu\", \"value\": \"1288_tu\"},"
                    "{\"key\": \"app_sid\", \"value\": \"1288_appsid\"}]},"
                "{\"key\":\"pic_width\",\"value\":\"1280\"},"
                "{\"key\":\"pic_height\", \"value\":\"720\"},"
                "{\"key\":\"video_vid\",\"value\":\"88888888\"},"
                "{\"key\":\"dislike_no_dsp\",\"value\":\"1\"},"
                "{\"key\":\"video_time_length\",\"value\":\"200\"},"
                "{\"key\":\"cmode\",\"value\":\"0\"},"
                "{\"key\":\"privacy_auth\",\"value\":\"2\"},"
                "{\"key\":\"crowdStatus\",\"value\":\"1\"},"
                "{\"key\":\"increase_ratios\",\"value\":\"%s\"},"
                "{\"key\":\"crowdPackageIds\",\"value\":\"%s\"},"
                "{\"key\":\"appInfo\",\"value\":\"%s\"}]}" % (mt_group, increase_ratios, crowd_package_ids, appinfo)
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict_1)

        bes_winq_xbox_data = [
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"100"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"200"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"300"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"4"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"5"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"6"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"7"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"8"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"9"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"10"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"11"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"12"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"13"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"14"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"15"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"16"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"17"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"18"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"19"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"20"
                }
            },
        ]


        for i in range(96):
            bes_winq_xbox_data = bes_winq_xbox_data + [ {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"100"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"200"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"300"
                }
            }]
            for m in range(1, 3):
                bes_winq_xbox_data = bes_winq_xbox_data + [ {
                        "status":"0",
                        "result_status":"0",
                        "result":{
                        "weight_lr_person":str(m + i * 2)
                        }
                } ]


        mapperdata1 = FeedAsXboxStubData()
        mapperdata1.setBesWinqAwareXbox_MapperData(len(bes_winq_xbox_data), bes_winq_xbox_data)
        self.t.xboxstub.setMapper(mapperdata1)

        results_winq = [{"instance_error_no": 0, "instance_results": \
            [{"q_error_no": 0, "q_name": "bes_winq_adx", "q": 0.007777, "pv": 1, "is_pv_conf": False}]}]
        # set deeproiq general
        results_general = [{"instance_error_no": 0, "instance_results": \
            [{"q_error_no": 0, "q_name": "feedroiq_deep_general", "q": 0.008888, "pv": 1, "is_pv_conf": False}]}]

        self.t.new_predictor_stub.setFeedRoiqDeepGeneralData(results_general)
        self.t.new_predictor_stub.setBesWinqAdxData(results_winq)


        ### 广告
        ###### 广告桩
        feedbsdata = FeedAsFeedProxyStubData()
        update = [\
            ### ocpc广告
            {"idea_id":111, "unit_id":111, "plan_id":111, "user_id":111, \
                    "match_type": 0, "mining_type": 22, \
                    "bid":4200, "bid_type":1, "q_value":100000, "ocpc_level":2, "ocpc_bid":10000, \
                    "trans_type":4, "ad_lib_src":4, "roi_q_value":8000, \
                    "general_trans_info":{"trans_id":1, "is_ocpc_deep":True, \
                    "deep_trans_type":27, "deep_ocpc_bid":40000}}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        
        ### 词表
        bes_winq_support_dict = BesWinqSupportDict()
        bes_winq_support_dict.append(**{"dim": 1, "adv_key":"111", "media_key": "1288_tu", 
            "boost_winq_info":"[\t1\t150000000\t1.1\t1.2\t10\t]"})
        bes_winq_support_dict.append(**{"dim": 4, "adv_key":"*", "media_key": "1288_tu", 
            "boost_winq_info":"[\t1\t150000000\t1.1\t1.2\t10\t]"})
        bes_winq_support_dict.append(**{"dim": 5, "adv_key":"*", "media_key": "1288_appsid", 
            "boost_winq_info":"[\t1\t150000000\t1.1\t1.2\t10\t]"})
        bes_winq_support_dict.append(**{"dim": 6, "adv_key":"*", "media_key": "700", 
            "boost_winq_info":"[\t1\t150000000\t1.1\t1.2\t10\t]"})
        self.t.feedas.setReloadFile(BesWinqSupportDict, bes_winq_support_dict)
        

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

        # exp_str = "[bes_winq_handler] adv[111] winq[7777]"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


        ##### 测试bes_winq_extract插件
        # exp_str = "[bes_winq_extract] adv[111] origin_winq[7777]"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # exp_str = "[bes_winq_extract] adv[111] ori_cpm is [15000000], coefficient is [1.100000], "\
        #         "tmp_ad_cpm is [16500002.000000], find bes_ecpm_bucket[267], ori_winq is [0.007777], "\
        #         "winq_aware_weight is [1.616211], new_winq is [0.037958]"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        # exp_str = "[bes_winq_extract] adv[111] ori_cpm is [15000000], coefficient is [2.100000], "\
        #         "tmp_ad_cpm is [31500002.000000], find bes_ecpm_bucket[268], ori_winq is [0.007777], "\
        #         "winq_aware_weight is [1.620117], new_winq is [0.038101]"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # exp_str = "[bes_winq_extract] winq_base set: adv[111] set winq_base[37958]"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # exp_str = "[bes_winq_extract] winq_list seek: adv[111] coefficient[1.00], winq_aware[37958]"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # exp_str = "[bes_winq_extract] winq_list seek: adv[111] coefficient[2.10], winq_aware[38101]"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


        # ##### 测试bes_winq_support插件
        # exp_str = "[bes_winq_support] [before_filter] adv_top1[111] winq_list_size[26], winq_base[37958], "\
        #         "ad_cpm[15000000], cmatch[700], appsid[1288_appsid], tu[1288_tu]"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # exp_str = "[bes_winq_support] adv_top1[111] winq_list_size[26], winq_base[37958], ad_cpm[15000000], "\
        #         "cmatch[700], appsid[1288_appsid], tu[1288_tu]"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # exp_str = "adv[111] winq_base[37958], coefficient[1.60], winq[38101], winq_lever[238], winq_thr[10] "\
        #         "so set max_coeffcient[1.60], max_winq[38101], winq_max_coef_flag[1]"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # exp_str = "[bes_winq_support] adv[111] max_coeffcient[1.60], and set adcpm_ratio[1.10] and price_ratio[1.20]"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # exp_str = "[bes_winq_support] adv[111] price[30], and ad_cpm_ratio[1.0000] before multiple"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # exp_str = "[bes_winq_support] adv[111] price[36], and ad_cpm_ratio[1.1000] after multiple "\
        #         "with adcpm_ratio[1.10] and price_ratio[1.20]"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # exp_str = "[bes_winq_extract] adv[111] coef_winq"\
        #     "[0.50_27320_0.60_29141_0.70_31080_0.80_33269_0.90_35472_1.00_37958_1.10_37958_1.20_37958_1.30_37958_"\
        #     "1.40_37958_1.50_37958_1.60_38101_1.70_38101_1.80_38101_1.90_38101_2.00_38101_2.10_38101_2.20_38101_"\
        #     "2.30_38101_2.40_38101_2.50_38101_2.60_38101_2.70_38101_2.80_38101_2.90_38101_3.00_38101]"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_winq_support_adx_param2(self):
        """
        cmatch*appsid*userid
        """
        ### 开关
        confdict = {\
                "DYNC_bes_compet_boost_abcs": "1",
                "DYNC_enable_bes_compet_vivo_log": "1",
                "DYNC_enable_print_crowd_bid_info_to_asplog": "1",
                "DYNC_bes_shop_increase_ratio": "1",
                "DYNC_increase_ratios_into_simu_log": "1",
                "DYNC_increase_ratio_into_proxy": "1",
                "DYNC_bes_close_personal_mode": "1",
                "DYNC_add_adx_trans": "1",
                "DYNC_enable_adx_media_attribute": "1",
                "DYNC_enable_as_fill_apk_name": "1",
                "DYNC_enable_apk_name_pv_filter": "1",
                "DYNC_enable_bes_mvp_budget": "1",
                "DYNC_enable_winq_list":"1",
                "DYNC_component_mt": 1,
                "DYNC_add_bes_cache": 1,
                "DYNC_fix_qimao_cache": 1,
                "DYNC_enable_redis": 1,
                "DYNC_notice_add_tu_appsid_fix": 1,
                "DYNC_add_litesearch_redis_module": 1,
                "DYNC_enable_check_bes_request_feeddnnbesq_status": 1,
                "DYNC_enable_add_bes_orig_ctrq_to_asp_log": 1,
                "DYNC_enable_cache_with_bs_roiq":1,
                "DYNC_ctcvrq_value_from_bs":1,
                "DYNC_enable_bes_remaindeeproiq_framework":1,
                "DYNC_enable_bes_winq_request":1,
                "DYNC_enable_winq_info_asp":"1",
                "DYNC_enable_coef_winq_asp":"1",
                "DYNC_enable_bes_winq_adx":"1",
                "DYNC_enable_bes_winq_param2":"1",
                "DYNC_enable_winq_use_continuous_feature":"1",
                "DYNC_enable_winq_to_adx":"1",
                "DYNC_bes_winq_limit_tu":"1"
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models", "new_predict_phases[phase_name=unified_p" \
                "redict_phase].models[model_name=feedasq].enabled", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_clear_user_lbs_feature", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_get_crowdpackage_appinfo", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_cuid_visit_mode", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_record_visit_mode", "1")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
            "gid_conf[gid=43].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_q_info_from_cache].alive", 1)
        

        # imas_tester
        appinfo = "[{'score':'0.0','id':'fa21c9b05ac4aac953c2912e5c1f6a90'}," \
                    "{'score':'0.0','id':'64680f396de48bfc4e97367589838288'}]"
        crowd_package_ids = "['1134065','1167717']"
        increase_ratios = "['com.kuaishou.nebula:2.00000','com.smile.gifmaker:3.00000']"
        mt_group = "[{'mt':'16515','size_group':[{'width':'640','height':'320'}]}]"
        confdict_1 = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":3,
            "req_print":"cuid:A377367517B4C7570DE8A5B1EB191DD2;",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"mt_group\", \"value\":\"%s\"},"
                "{\"key\":\"fenrun_1288\", \"value_list\":["
                    "{\"key\": \"tu\", \"value\": \"1288_tu\"},"
                    "{\"key\": \"app_sid\", \"value\": \"1288_appsid\"}]},"
                "{\"key\":\"pic_width\",\"value\":\"1280\"},"
                "{\"key\":\"pic_height\", \"value\":\"720\"},"
                "{\"key\":\"video_vid\",\"value\":\"88888888\"},"
                "{\"key\":\"dislike_no_dsp\",\"value\":\"1\"},"
                "{\"key\":\"video_time_length\",\"value\":\"200\"},"
                "{\"key\":\"cmode\",\"value\":\"0\"},"
                "{\"key\":\"privacy_auth\",\"value\":\"2\"},"
                "{\"key\":\"crowdStatus\",\"value\":\"1\"},"
                "{\"key\":\"increase_ratios\",\"value\":\"%s\"},"
                "{\"key\":\"crowdPackageIds\",\"value\":\"%s\"},"
                "{\"key\":\"appInfo\",\"value\":\"%s\"}]}" % (mt_group, increase_ratios, crowd_package_ids, appinfo)
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict_1)

        bes_winq_xbox_data = [
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"100"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"200"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"300"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"4"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"5"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"6"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"7"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"8"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"9"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"10"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"11"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"12"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"13"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"14"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"15"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"16"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"17"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"18"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"19"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"20"
                }
            },
        ]


        for i in range(96):
            bes_winq_xbox_data = bes_winq_xbox_data + [ {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"100"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"200"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"300"
                }
            }]
            for m in range(1, 3):
                bes_winq_xbox_data = bes_winq_xbox_data + [ {
                        "status":"0",
                        "result_status":"0",
                        "result":{
                        "weight_lr_person":str(m + i * 2)
                        }
                } ]


        mapperdata1 = FeedAsXboxStubData()
        mapperdata1.setBesWinqAwareXbox_MapperData(len(bes_winq_xbox_data), bes_winq_xbox_data)
        self.t.xboxstub.setMapper(mapperdata1)

        results_winq = [{"instance_error_no": 0, "instance_results": \
            [{"q_error_no": 0, "q_name": "bes_winq_adx", "q": 0.007777, "pv": 1, "is_pv_conf": False},
            {"q_error_no": 0, "q_name": "bes_winq_param2", "q": 0.00666, "pv": 1, "is_pv_conf": False}]}]
        # set deeproiq general
        results_general = [{"instance_error_no": 0, "instance_results": \
            [{"q_error_no": 0, "q_name": "feedroiq_deep_general", "q": 0.008888, "pv": 1, "is_pv_conf": False}]}]

        self.t.new_predictor_stub.setFeedRoiqDeepGeneralData(results_general)
        self.t.new_predictor_stub.setBesWinqAdxData(results_winq)


        ### 广告
        ###### 广告桩
        feedbsdata = FeedAsFeedProxyStubData()
        update = [\
            ### ocpc广告
            {"idea_id":111, "unit_id":111, "plan_id":111, "user_id":111, \
                    "match_type": 0, "mining_type": 22, \
                    "bid":4200, "bid_type":1, "q_value":100000, "ocpc_level":2, "ocpc_bid":10000, \
                    "trans_type":4, "ad_lib_src":4, "roi_q_value":8000, \
                    "general_trans_info":{"trans_id":1, "is_ocpc_deep":True, \
                    "deep_trans_type":27, "deep_ocpc_bid":40000}}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        
        ### 词表
        bes_winq_support_dict = BesWinqSupportDict()
        bes_winq_support_dict.append(**{"dim": 1, "adv_key":"111", "media_key": "1288_tu", 
            "boost_winq_info":"[\t1\t150000000\t1.1\t1.2\t10\t]"})
        bes_winq_support_dict.append(**{"dim": 4, "adv_key":"*", "media_key": "1288_tu", 
            "boost_winq_info":"[\t1\t150000000\t1.1\t1.2\t10\t]"})
        bes_winq_support_dict.append(**{"dim": 5, "adv_key":"*", "media_key": "1288_appsid", 
            "boost_winq_info":"[\t1\t150000000\t1.1\t1.2\t10\t]"})
        bes_winq_support_dict.append(**{"dim": 6, "adv_key":"*", "media_key": "700", 
            "boost_winq_info":"[\t1\t150000000\t1.1\t1.2\t10\t]"})
        self.t.feedas.setReloadFile(BesWinqSupportDict, bes_winq_support_dict)

        bes_winq_limit_tu_dict = BesWinqLimitTuDict()
        bes_winq_limit_tu_dict.append(**{"bes_tu_type": 0, "cmatch":700, "tu": "*"})
        bes_winq_limit_tu_dict.append(**{"bes_tu_type": 2, "cmatch":700, "tu": "*"})
        self.t.feedas.setReloadFile(BesWinqLimitTuDict, bes_winq_limit_tu_dict)
        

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

        exp_str = "[bes_winq_handler] adv[111] winq[7777]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_handler] adv[111] winq_param2[6660]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[set_bes_winq_params] set_bes_winq_params func in:"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[set_bes_winq_params] [before extract] adv[111] adx_winq_stra[0], "\
            "adv->winq[7777], adv->winq_param2[6660]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[set_bes_winq_params] adv[111] adx_winq_stra[1], winq_param1[7777], winq_param2[6660]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[set_bes_winq_params] set_bes_winq_params func out"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        #### 测试bes_winq_extract插件
        exp_str = "[bes_winq_extract] adv[111] origin_winq[7777]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_extract] param1 is [-4.848777], param2 is [-5.004953]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_extract] wide_side_weight is [3.875061]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_extract] winq_list emplace_back: adv[111] coefficient[0.80], winq_aware[45]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_extract] winq_base set: adv[111] set winq_base[45]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_extract] cmatch[700], tu[1288_tu], bes_adcpm_flow_type[0], adx_winq_stra[1],"\
            " winq_param1[7777], winq_param2[6660]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_winq_support_profit1(self):
        """
        撬动比 上抬策略
        """
        ### 开关
        confdict = {\
                "DYNC_bes_compet_boost_abcs": "1",
                "DYNC_enable_bes_compet_vivo_log": "1",
                "DYNC_enable_print_crowd_bid_info_to_asplog": "1",
                "DYNC_bes_shop_increase_ratio": "1",
                "DYNC_increase_ratios_into_simu_log": "1",
                "DYNC_increase_ratio_into_proxy": "1",
                "DYNC_bes_close_personal_mode": "1",
                "DYNC_add_adx_trans": "1",
                "DYNC_enable_adx_media_attribute": "1",
                "DYNC_enable_as_fill_apk_name": "1",
                "DYNC_enable_apk_name_pv_filter": "1",
                "DYNC_enable_bes_mvp_budget": "1",
                "DYNC_enable_winq_list":"1",
                "DYNC_component_mt": 1,
                "DYNC_add_bes_cache": 1,
                "DYNC_fix_qimao_cache": 1,
                "DYNC_enable_redis": 1,
                "DYNC_notice_add_tu_appsid_fix": 1,
                "DYNC_add_litesearch_redis_module": 1,
                "DYNC_enable_check_bes_request_feeddnnbesq_status": 1,
                "DYNC_enable_add_bes_orig_ctrq_to_asp_log": 1,
                "DYNC_enable_cache_with_bs_roiq":1,
                "DYNC_ctcvrq_value_from_bs":1,
                "DYNC_enable_bes_remaindeeproiq_framework":1,
                "DYNC_enable_bes_winq_request":1,
                "DYNC_enable_winq_info_asp":"1",
                "DYNC_enable_coef_winq_asp":"1",
                "DYNC_bes_winq_support_profit":"1",
                "DYNC_bes_winq_support_lever":"1",
                "DYNC_enable_init_ee_ratio":"1"
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models", "new_predict_phases[phase_name=unified_p" \
                "redict_phase].models[model_name=feedasq].enabled", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_clear_user_lbs_feature", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_get_crowdpackage_appinfo", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_cuid_visit_mode", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_record_visit_mode", "1")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
            "gid_conf[gid=43].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_q_info_from_cache].alive", 1)
        

        # imas_tester
        appinfo = "[{'score':'0.0','id':'fa21c9b05ac4aac953c2912e5c1f6a90'}," \
                    "{'score':'0.0','id':'64680f396de48bfc4e97367589838288'}]"
        crowd_package_ids = "['1134065','1167717']"
        increase_ratios = "['com.kuaishou.nebula:2.00000','com.smile.gifmaker:3.00000']"
        mt_group = "[{'mt':'16515','size_group':[{'width':'640','height':'320'}]}]"
        confdict_1 = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":3,
            "req_print":"cuid:A377367517B4C7570DE8A5B1EB191DD2;",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"mt_group\", \"value\":\"%s\"},"
                "{\"key\":\"fenrun_1288\", \"value_list\":["
                    "{\"key\": \"tu\", \"value\": \"1288_tu\"},"
                    "{\"key\": \"app_sid\", \"value\": \"1288_appsid\"}]},"
                "{\"key\":\"pic_width\",\"value\":\"1280\"},"
                "{\"key\":\"pic_height\", \"value\":\"720\"},"
                "{\"key\":\"video_vid\",\"value\":\"88888888\"},"
                "{\"key\":\"dislike_no_dsp\",\"value\":\"1\"},"
                "{\"key\":\"video_time_length\",\"value\":\"200\"},"
                "{\"key\":\"cmode\",\"value\":\"0\"},"
                "{\"key\":\"privacy_auth\",\"value\":\"2\"},"
                "{\"key\":\"crowdStatus\",\"value\":\"1\"},"
                "{\"key\":\"increase_ratios\",\"value\":\"%s\"},"
                "{\"key\":\"crowdPackageIds\",\"value\":\"%s\"},"
                "{\"key\":\"appInfo\",\"value\":\"%s\"}]}" % (mt_group, increase_ratios, crowd_package_ids, appinfo)
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict_1)

        bes_winq_xbox_data = [
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"100"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"200"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"300"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"4"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"5"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"6"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"7"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"8"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"9"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"10"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"11"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"12"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"13"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"14"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"15"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"16"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"17"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"18"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"19"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"20"
                }
            },
        ]


        for i in range(265):
            bes_winq_xbox_data = bes_winq_xbox_data + [ {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"100"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"200"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"300"
                }
            }]
            for m in range(1, 3):
                bes_winq_xbox_data = bes_winq_xbox_data + [ {
                        "status":"0",
                        "result_status":"0",
                        "result":{
                        "weight_lr_person":str(m + i * 2)
                        }
                } ]


        mapperdata1 = FeedAsXboxStubData()
        mapperdata1.setBesWinqAwareXbox_MapperData(len(bes_winq_xbox_data), bes_winq_xbox_data)
        self.t.xboxstub.setMapper(mapperdata1)

        results_winq = [{"instance_error_no": 0, "instance_results": \
            [{"q_error_no": 0, "q_name": "bes_winq", "q": 0.007777, "pv": 1, "is_pv_conf": False}]}]
        # set deeproiq general
        results_general = [{"instance_error_no": 0, "instance_results": \
            [{"q_error_no": 0, "q_name": "feedroiq_deep_general", "q": 0.008888, "pv": 1, "is_pv_conf": False}]}]

        self.t.new_predictor_stub.setFeedRoiqDeepGeneralData(results_general)
        self.t.new_predictor_stub.setBesWinqData(results_winq)


        ### 广告
        ###### 广告桩
        feedbsdata = FeedAsFeedProxyStubData()
        update = [\
            ### ocpc广告
            {"idea_id":111, "unit_id":111, "plan_id":111, "user_id":111, \
                    "match_type": 0, "mining_type": 22, \
                    "bid":4200, "bid_type":1, "q_value":100000, "ocpc_level":2, "ocpc_bid":10000, \
                    "trans_type":4, "ad_lib_src":4, "roi_q_value":8000, \
                    "general_trans_info":{"trans_id":1, "is_ocpc_deep":True, \
                    "deep_trans_type":27, "deep_ocpc_bid":40000}}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        
        ### 词表
        bes_winq_support_dict = BesWinqSupportDict()
        bes_winq_support_dict.append(**{"dim": 1, "adv_key":"111", "media_key": "1288_tu", 
            "boost_winq_info":"[\t1\t150000000\t1.1\t1.2\t10\t]"})
        bes_winq_support_dict.append(**{"dim": 4, "adv_key":"*", "media_key": "1288_tu", 
            "boost_winq_info":"[\t1\t150000000\t1.1\t1.2\t10\t]"})
        bes_winq_support_dict.append(**{"dim": 5, "adv_key":"*", "media_key": "1288_appsid", 
            "boost_winq_info":"[\t1\t150000000\t1.1\t1.2\t10\t]"})
        bes_winq_support_dict.append(**{"dim": 6, "adv_key":"*", "media_key": "700", 
            "boost_winq_info":"[\t1\t150000000\t1.1\t1.2\t10\t]"})
        self.t.feedas.setReloadFile(BesWinqSupportDict, bes_winq_support_dict)


        bes_winq_support_profit_dict = BesWinqSupportProfitDict()
        bes_winq_support_profit_dict.append(**{"dim": 6, "media_key": "700", "user_id": 0, 
            "mining_type": -2, "boost_winq_profit_info":"[\t1\t500000000\t3\t0.9\t10\t1.6\t1.5\t10\t]"})
        self.t.feedas.setReloadFile(BesWinqSupportProfitDict, bes_winq_support_profit_dict)

        bes_winq_online_profit_dict = BesWinqOnlineProfitDict()
        bes_winq_online_profit_dict.append(**{"dim": 6, "media_key": "700", "user_id": 0, 
            "mining_type": -2, "boost_online_profit_info":"[\t1\t500000000\t0.6\t3\t0.9\t1.02\t1.1\t1.1\t0.98\t]"})
        self.t.feedas.setReloadFile(BesWinqOnlineProfitDict, bes_winq_online_profit_dict)
        

        #### ctrq
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":111, "ctrq":100000})
        idea_ctrq_dict.append(**{"idea_id":222, "ctrq":100000})
        idea_ctrq_dict.append(**{"idea_id":333, "ctrq":100000})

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

        exp_str = "[bes_winq_handler] adv[111] winq[7777]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


        ##### 测试bes_winq_extract插件
        exp_str = "[bes_winq_extract] adv[111] origin_winq[7777]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_extract] adv[111] ori_cpm is [15000000], coefficient is [1.100000], "\
                "tmp_ad_cpm is [16500002.000000], find bes_ecpm_bucket[267], ori_winq is [0.007777], "\
                "winq_aware_weight is [1.616211], new_winq is [0.037958]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "[bes_winq_extract] adv[111] ori_cpm is [15000000], coefficient is [2.100000], "\
                "tmp_ad_cpm is [31500002.000000], find bes_ecpm_bucket[268], ori_winq is [0.007777], "\
                "winq_aware_weight is [1.620117], new_winq is [0.038101]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_extract] winq_base set: adv[111] set winq_base[37958]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_extract] winq_list seek: adv[111] coefficient[1.00], winq_aware[37958]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_extract] winq_list seek: adv[111] coefficient[2.10], winq_aware[38101]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


        ##### 测试bes_winq_support插件
        exp_str = "[bes_winq_support] adv[111] seek BesWinqSupportProfitDict, set tag[3], "\
            "down_adcpm_ratio[0.90], down_winq_thr[10], up_adcpm_ratio[1.60], up_price_ratio[1.50], up_winq_thr[10]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_support] adv[111] tag is [3], winq_base[37958], coeffficient[0.90], "\
            "winq[35472], winq_lever[24860]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_support] adv[111] winq_base[37958], coeffficient[1.60], "\
            "winq[38101], winq_lever[238]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_support] adv[111] winq_base[37958], coeffficient[1.70], "\
            "winq[38101], winq_lever[204]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_support] adv[111] winq_base[37958], coefficient[1.60], winq[38101], "\
            "winq_lever[238], up_winq_thr[10] so set max_coeffcient[1.60], max_winq[38101], winq_stra[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_support] adv[111] max_coeffcient[1.60], and set up_adcpm_ratio[1.07] "\
            "and up_price_ratio[1.50], price[30], and ad_cpm_ratio[1.0000] before multiple"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_support] adv[111] price[45], and ad_cpm_ratio[1.0667] after multiple "\
            "with up_adcpm_ratio[1.07] and up_price_ratio[1.50], winq_stra[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_support] adv[111] winq_stra_profit[15000000_30##2_1.60_38101#1.07_1.50]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_winq_support_profit2(self):
        """
        撬动比 下压策略
        """
        ### 开关
        confdict = {\
                "DYNC_bes_compet_boost_abcs": "1",
                "DYNC_enable_bes_compet_vivo_log": "1",
                "DYNC_enable_print_crowd_bid_info_to_asplog": "1",
                "DYNC_bes_shop_increase_ratio": "1",
                "DYNC_increase_ratios_into_simu_log": "1",
                "DYNC_increase_ratio_into_proxy": "1",
                "DYNC_bes_close_personal_mode": "1",
                "DYNC_add_adx_trans": "1",
                "DYNC_enable_adx_media_attribute": "1",
                "DYNC_enable_as_fill_apk_name": "1",
                "DYNC_enable_apk_name_pv_filter": "1",
                "DYNC_enable_bes_mvp_budget": "1",
                "DYNC_enable_winq_list":"1",
                "DYNC_component_mt": 1,
                "DYNC_add_bes_cache": 1,
                "DYNC_fix_qimao_cache": 1,
                "DYNC_enable_redis": 1,
                "DYNC_notice_add_tu_appsid_fix": 1,
                "DYNC_add_litesearch_redis_module": 1,
                "DYNC_enable_check_bes_request_feeddnnbesq_status": 1,
                "DYNC_enable_add_bes_orig_ctrq_to_asp_log": 1,
                "DYNC_enable_cache_with_bs_roiq":1,
                "DYNC_ctcvrq_value_from_bs":1,
                "DYNC_enable_bes_remaindeeproiq_framework":1,
                "DYNC_enable_bes_winq_request":1,
                "DYNC_enable_winq_info_asp":"1",
                "DYNC_enable_coef_winq_asp":"1",
                "DYNC_bes_winq_support_profit":"1",
                "DYNC_bes_winq_support_lever":"1",
                "DYNC_enable_init_ee_ratio":"1"
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models", "new_predict_phases[phase_name=unified_p" \
                "redict_phase].models[model_name=feedasq].enabled", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_clear_user_lbs_feature", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_get_crowdpackage_appinfo", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_cuid_visit_mode", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_record_visit_mode", "1")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
            "gid_conf[gid=43].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_q_info_from_cache].alive", 1)
        

        # imas_tester
        appinfo = "[{'score':'0.0','id':'fa21c9b05ac4aac953c2912e5c1f6a90'}," \
                    "{'score':'0.0','id':'64680f396de48bfc4e97367589838288'}]"
        crowd_package_ids = "['1134065','1167717']"
        increase_ratios = "['com.kuaishou.nebula:2.00000','com.smile.gifmaker:3.00000']"
        mt_group = "[{'mt':'16515','size_group':[{'width':'640','height':'320'}]}]"
        confdict_1 = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":3,
            "req_print":"cuid:A377367517B4C7570DE8A5B1EB191DD2;",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"mt_group\", \"value\":\"%s\"},"
                "{\"key\":\"fenrun_1288\", \"value_list\":["
                    "{\"key\": \"tu\", \"value\": \"1288_tu\"},"
                    "{\"key\": \"app_sid\", \"value\": \"1288_appsid\"}]},"
                "{\"key\":\"pic_width\",\"value\":\"1280\"},"
                "{\"key\":\"pic_height\", \"value\":\"720\"},"
                "{\"key\":\"video_vid\",\"value\":\"88888888\"},"
                "{\"key\":\"dislike_no_dsp\",\"value\":\"1\"},"
                "{\"key\":\"video_time_length\",\"value\":\"200\"},"
                "{\"key\":\"cmode\",\"value\":\"0\"},"
                "{\"key\":\"privacy_auth\",\"value\":\"2\"},"
                "{\"key\":\"crowdStatus\",\"value\":\"1\"},"
                "{\"key\":\"increase_ratios\",\"value\":\"%s\"},"
                "{\"key\":\"crowdPackageIds\",\"value\":\"%s\"},"
                "{\"key\":\"appInfo\",\"value\":\"%s\"}]}" % (mt_group, increase_ratios, crowd_package_ids, appinfo)
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict_1)

        bes_winq_xbox_data = [
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"100"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"200"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"300"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"4"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"5"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"6"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"7"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"8"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"9"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"10"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"11"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"12"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"13"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"14"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"15"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"16"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"17"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"18"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"19"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"20"
                }
            },
        ]


        for i in range(265):
            bes_winq_xbox_data = bes_winq_xbox_data + [ {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"100"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"200"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"300"
                }
            }]
            for m in range(1, 3):
                bes_winq_xbox_data = bes_winq_xbox_data + [ {
                        "status":"0",
                        "result_status":"0",
                        "result":{
                        "weight_lr_person":str(m + i * 2)
                        }
                } ]


        mapperdata1 = FeedAsXboxStubData()
        mapperdata1.setBesWinqAwareXbox_MapperData(len(bes_winq_xbox_data), bes_winq_xbox_data)
        self.t.xboxstub.setMapper(mapperdata1)

        results_winq = [{"instance_error_no": 0, "instance_results": \
            [{"q_error_no": 0, "q_name": "bes_winq", "q": 0.007777, "pv": 1, "is_pv_conf": False}]}]
        # set deeproiq general
        results_general = [{"instance_error_no": 0, "instance_results": \
            [{"q_error_no": 0, "q_name": "feedroiq_deep_general", "q": 0.008888, "pv": 1, "is_pv_conf": False}]}]

        self.t.new_predictor_stub.setFeedRoiqDeepGeneralData(results_general)
        self.t.new_predictor_stub.setBesWinqData(results_winq)


        ### 广告
        ###### 广告桩
        feedbsdata = FeedAsFeedProxyStubData()
        update = [\
            ### ocpc广告
            {"idea_id":111, "unit_id":111, "plan_id":111, "user_id":111, \
                    "match_type": 0, "mining_type": 22, \
                    "bid":4200, "bid_type":1, "q_value":100000, "ocpc_level":2, "ocpc_bid":10000, \
                    "trans_type":4, "ad_lib_src":4, "roi_q_value":8000, \
                    "general_trans_info":{"trans_id":1, "is_ocpc_deep":True, \
                    "deep_trans_type":27, "deep_ocpc_bid":40000}}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        
        ### 词表
        bes_winq_support_dict = BesWinqSupportDict()
        bes_winq_support_dict.append(**{"dim": 1, "adv_key":"111", "media_key": "1288_tu", 
            "boost_winq_info":"[\t1\t150000000\t1.1\t1.2\t10\t]"})
        bes_winq_support_dict.append(**{"dim": 4, "adv_key":"*", "media_key": "1288_tu", 
            "boost_winq_info":"[\t1\t150000000\t1.1\t1.2\t10\t]"})
        bes_winq_support_dict.append(**{"dim": 5, "adv_key":"*", "media_key": "1288_appsid", 
            "boost_winq_info":"[\t1\t150000000\t1.1\t1.2\t10\t]"})
        bes_winq_support_dict.append(**{"dim": 6, "adv_key":"*", "media_key": "700", 
            "boost_winq_info":"[\t1\t150000000\t1.1\t1.2\t10\t]"})
        self.t.feedas.setReloadFile(BesWinqSupportDict, bes_winq_support_dict)


        bes_winq_support_profit_dict = BesWinqSupportProfitDict()
        bes_winq_support_profit_dict.append(**{"dim": 6, "media_key": "700", "user_id": 0, 
            "mining_type": -2, "boost_winq_profit_info":"[\t1\t500000000\t3\t0.5\t30000\t1.1\t1.1\t10\t]"})
        self.t.feedas.setReloadFile(BesWinqSupportProfitDict, bes_winq_support_profit_dict)

        bes_winq_online_profit_dict = BesWinqOnlineProfitDict()
        bes_winq_online_profit_dict.append(**{"dim": 6, "media_key": "700", "user_id": 0, 
            "mining_type": -2, "boost_online_profit_info":"[\t1\t500000000\t0.6\t3\t0.9\t1.02\t1.1\t1.1\t0.98\t]"})
        self.t.feedas.setReloadFile(BesWinqOnlineProfitDict, bes_winq_online_profit_dict)
        

        #### ctrq
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":111, "ctrq":100000})
        idea_ctrq_dict.append(**{"idea_id":222, "ctrq":100000})
        idea_ctrq_dict.append(**{"idea_id":333, "ctrq":100000})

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

        exp_str = "[bes_winq_handler] adv[111] winq[7777]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


        ##### 测试bes_winq_extract插件
        exp_str = "[bes_winq_extract] adv[111] origin_winq[7777]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_extract] adv[111] ori_cpm is [15000000], coefficient is [1.100000], "\
                "tmp_ad_cpm is [16500002.000000], find bes_ecpm_bucket[267], ori_winq is [0.007777], "\
                "winq_aware_weight is [1.616211], new_winq is [0.037958]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "[bes_winq_extract] adv[111] ori_cpm is [15000000], coefficient is [2.100000], "\
                "tmp_ad_cpm is [31500002.000000], find bes_ecpm_bucket[268], ori_winq is [0.007777], "\
                "winq_aware_weight is [1.620117], new_winq is [0.038101]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_extract] winq_base set: adv[111] set winq_base[37958]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_extract] winq_list seek: adv[111] coefficient[1.00], winq_aware[37958]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_extract] winq_list seek: adv[111] coefficient[2.10], winq_aware[38101]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


        ##### 测试bes_winq_support插件
        exp_str = "[bes_winq_support] adv[111] seek BesWinqSupportProfitDict, set tag[3], "\
            "down_adcpm_ratio[0.50], down_winq_thr[30000], up_adcpm_ratio[1.10], up_price_ratio[1.10], up_winq_thr[10]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_support] adv[111] tag is [3], winq_base[37958], coeffficient[0.50], "\
            "winq[27320], winq_lever[21276]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_support] adv[111] tag is [3], winq_base[37958], coeffficient[0.60], "\
            "winq[29141], winq_lever[22042]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_support] adv[111] seek BesWinqSupportProfitDict, set tag[3], "\
            "down_adcpm_ratio[0.50], down_winq_thr[30000], up_adcpm_ratio[1.10], up_price_ratio[1.10], "\
            "up_winq_thr[10]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_support] adv[111] ad_cpm_ratio[0.5000] after multiple with down_adcpm_ratio[0.50], "\
            "ee_fc_label[2], ee_ratio[1.00], winq_stra[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_support] adv[111] winq_stra_profit[15000000_30##1_0.50_27320#0.50]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def test_winq_support_profit3(self):
        """
        在线利润 下压策略
        """
        ### 开关
        confdict = {\
                "DYNC_bes_compet_boost_abcs": "1",
                "DYNC_enable_bes_compet_vivo_log": "1",
                "DYNC_enable_print_crowd_bid_info_to_asplog": "1",
                "DYNC_bes_shop_increase_ratio": "1",
                "DYNC_increase_ratios_into_simu_log": "1",
                "DYNC_increase_ratio_into_proxy": "1",
                "DYNC_bes_close_personal_mode": "1",
                "DYNC_add_adx_trans": "1",
                "DYNC_enable_adx_media_attribute": "1",
                "DYNC_enable_as_fill_apk_name": "1",
                "DYNC_enable_apk_name_pv_filter": "1",
                "DYNC_enable_bes_mvp_budget": "1",
                "DYNC_enable_winq_list":"1",
                "DYNC_component_mt": 1,
                "DYNC_add_bes_cache": 1,
                "DYNC_fix_qimao_cache": 1,
                "DYNC_enable_redis": 1,
                "DYNC_notice_add_tu_appsid_fix": 1,
                "DYNC_add_litesearch_redis_module": 1,
                "DYNC_enable_check_bes_request_feeddnnbesq_status": 1,
                "DYNC_enable_add_bes_orig_ctrq_to_asp_log": 1,
                "DYNC_enable_cache_with_bs_roiq":1,
                "DYNC_ctcvrq_value_from_bs":1,
                "DYNC_enable_bes_remaindeeproiq_framework":1,
                "DYNC_enable_bes_winq_request":1,
                "DYNC_enable_winq_info_asp":"1",
                "DYNC_enable_coef_winq_asp":"1",
                "DYNC_bes_winq_support_profit":"1",
                "DYNC_bes_winq_support_online_profit":"1",
                "DYNC_enable_init_ee_ratio":"1"
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models", "new_predict_phases[phase_name=unified_p" \
                "redict_phase].models[model_name=feedasq].enabled", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_clear_user_lbs_feature", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_get_crowdpackage_appinfo", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_cuid_visit_mode", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_record_visit_mode", "1")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
            "gid_conf[gid=43].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_q_info_from_cache].alive", 1)
        

        # imas_tester
        appinfo = "[{'score':'0.0','id':'fa21c9b05ac4aac953c2912e5c1f6a90'}," \
                    "{'score':'0.0','id':'64680f396de48bfc4e97367589838288'}]"
        crowd_package_ids = "['1134065','1167717']"
        increase_ratios = "['com.kuaishou.nebula:2.00000','com.smile.gifmaker:3.00000']"
        mt_group = "[{'mt':'16515','size_group':[{'width':'640','height':'320'}]}]"
        confdict_1 = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":3,
            "req_print":"cuid:A377367517B4C7570DE8A5B1EB191DD2;",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"mt_group\", \"value\":\"%s\"},"
                "{\"key\":\"fenrun_1288\", \"value_list\":["
                    "{\"key\": \"tu\", \"value\": \"1288_tu\"},"
                    "{\"key\": \"app_sid\", \"value\": \"1288_appsid\"}]},"
                "{\"key\":\"pic_width\",\"value\":\"1280\"},"
                "{\"key\":\"pic_height\", \"value\":\"720\"},"
                "{\"key\":\"video_vid\",\"value\":\"88888888\"},"
                "{\"key\":\"dislike_no_dsp\",\"value\":\"1\"},"
                "{\"key\":\"video_time_length\",\"value\":\"200\"},"
                "{\"key\":\"cmode\",\"value\":\"0\"},"
                "{\"key\":\"privacy_auth\",\"value\":\"2\"},"
                "{\"key\":\"crowdStatus\",\"value\":\"1\"},"
                "{\"key\":\"increase_ratios\",\"value\":\"%s\"},"
                "{\"key\":\"crowdPackageIds\",\"value\":\"%s\"},"
                "{\"key\":\"appInfo\",\"value\":\"%s\"}]}" % (mt_group, increase_ratios, crowd_package_ids, appinfo)
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict_1)

        bes_winq_xbox_data = [
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"100"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"200"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"300"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"4"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"5"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"6"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"7"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"8"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"9"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"10"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"11"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"12"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"13"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"14"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"15"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"16"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"17"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"18"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"19"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"20"
                }
            },
        ]


        for i in range(265):
            bes_winq_xbox_data = bes_winq_xbox_data + [ {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"100"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"200"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"300"
                }
            }]
            for m in range(1, 3):
                bes_winq_xbox_data = bes_winq_xbox_data + [ {
                        "status":"0",
                        "result_status":"0",
                        "result":{
                        "weight_lr_person":str(m + i * 2)
                        }
                } ]


        mapperdata1 = FeedAsXboxStubData()
        mapperdata1.setBesWinqAwareXbox_MapperData(len(bes_winq_xbox_data), bes_winq_xbox_data)
        self.t.xboxstub.setMapper(mapperdata1)

        results_winq = [{"instance_error_no": 0, "instance_results": \
            [{"q_error_no": 0, "q_name": "bes_winq", "q": 0.007777, "pv": 1, "is_pv_conf": False}]}]
        # set deeproiq general
        results_general = [{"instance_error_no": 0, "instance_results": \
            [{"q_error_no": 0, "q_name": "feedroiq_deep_general", "q": 0.008888, "pv": 1, "is_pv_conf": False}]}]

        self.t.new_predictor_stub.setFeedRoiqDeepGeneralData(results_general)
        self.t.new_predictor_stub.setBesWinqData(results_winq)


        ### 广告
        ###### 广告桩
        feedbsdata = FeedAsFeedProxyStubData()
        update = [\
            ### ocpc广告
            {"idea_id":111, "unit_id":111, "plan_id":111, "user_id":111, \
                    "match_type": 0, "mining_type": 22, \
                    "bid":4200, "bid_type":1, "q_value":100000, "ocpc_level":2, "ocpc_bid":10000, \
                    "trans_type":4, "ad_lib_src":4, "roi_q_value":8000, \
                    "general_trans_info":{"trans_id":1, "is_ocpc_deep":True, \
                    "deep_trans_type":27, "deep_ocpc_bid":40000}}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        
        ### 词表
        bes_winq_support_dict = BesWinqSupportDict()
        bes_winq_support_dict.append(**{"dim": 1, "adv_key":"111", "media_key": "1288_tu", 
            "boost_winq_info":"[\t1\t150000000\t1.1\t1.2\t10\t]"})
        bes_winq_support_dict.append(**{"dim": 4, "adv_key":"*", "media_key": "1288_tu", 
            "boost_winq_info":"[\t1\t150000000\t1.1\t1.2\t10\t]"})
        bes_winq_support_dict.append(**{"dim": 5, "adv_key":"*", "media_key": "1288_appsid", 
            "boost_winq_info":"[\t1\t150000000\t1.1\t1.2\t10\t]"})
        bes_winq_support_dict.append(**{"dim": 6, "adv_key":"*", "media_key": "700", 
            "boost_winq_info":"[\t1\t150000000\t1.1\t1.2\t10\t]"})
        self.t.feedas.setReloadFile(BesWinqSupportDict, bes_winq_support_dict)


        bes_winq_support_profit_dict = BesWinqSupportProfitDict()
        bes_winq_support_profit_dict.append(**{"dim": 6, "media_key": "700", "user_id": 0, 
            "mining_type": -2, "boost_winq_profit_info":"[\t1\t500000000\t3\t0.9\t30000\t1.1\t1.1\t10\t]"})
        self.t.feedas.setReloadFile(BesWinqSupportProfitDict, bes_winq_support_profit_dict)

        bes_winq_online_profit_dict = BesWinqOnlineProfitDict()
        bes_winq_online_profit_dict.append(**{"dim": 6, "media_key": "700", "user_id": 0, 
            "mining_type": -2, "boost_online_profit_info":"[\t1\t500000000\t0.6\t3\t0.5\t1.02\t1.1\t1.1\t0.98\t]"})
        self.t.feedas.setReloadFile(BesWinqOnlineProfitDict, bes_winq_online_profit_dict)
        

        #### ctrq
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":111, "ctrq":100000})
        idea_ctrq_dict.append(**{"idea_id":222, "ctrq":100000})
        idea_ctrq_dict.append(**{"idea_id":333, "ctrq":100000})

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

        exp_str = "[bes_winq_handler] adv[111] winq[7777]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


        ##### 测试bes_winq_extract插件
        exp_str = "[bes_winq_extract] adv[111] origin_winq[7777]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_extract] adv[111] ori_cpm is [15000000], coefficient is [1.100000], "\
                "tmp_ad_cpm is [16500002.000000], find bes_ecpm_bucket[267], ori_winq is [0.007777], "\
                "winq_aware_weight is [1.616211], new_winq is [0.037958]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "[bes_winq_extract] adv[111] ori_cpm is [15000000], coefficient is [2.100000], "\
                "tmp_ad_cpm is [31500002.000000], find bes_ecpm_bucket[268], ori_winq is [0.007777], "\
                "winq_aware_weight is [1.620117], new_winq is [0.038101]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_extract] winq_base set: adv[111] set winq_base[37958]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_extract] winq_list seek: adv[111] coefficient[1.00], winq_aware[37958]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_extract] winq_list seek: adv[111] coefficient[2.10], winq_aware[38101]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


        ##### 测试bes_winq_support插件
        exp_str = "[bes_winq_support] adv[111] seek BesWinqOnlineProfitDict, set tac_ratio[0.60], "\
            "tag[3], down_adcpm_ratio[0.50], increase_profit_ratio[1.02], up_adcpm_ratio[1.10], "\
            "up_price_ratio[1.10], decrease_profit_ratio[0.98]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[calc_online_profit] calc_online_profit->adv[111], bid_type[1] ocpc_level[2] ocpm_level[0] "\
            "charge_mode[0], ad_cpm_ratio[1.0000], cur_winq[27320], used_price_ratio[1.0000], "\
            "used_adcpm_ratio[0.5000], so get ori_adcpm[15000000], income[409800], outcome[122940], profit[286860]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[calc_online_profit] calc_online_profit->adv[111], bid_type[1] ocpc_level[2] ocpm_level[0] "\
            "charge_mode[0], ad_cpm_ratio[1.0000], cur_winq[37958], used_price_ratio[1.0000], "\
            "used_adcpm_ratio[1.0000], so get ori_adcpm[15000000], income[569370], outcome[341622], profit[227748]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_support] adv[111] profit[286860], increase_profit_ratio[1.02], "\
            "so set min_coeffcient[0.50], winq_stra[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_support] adv[111] ad_cpm_ratio[0.5000] after multiple with "\
            "down_adcpm_ratio[0.50], ee_fc_label[2], ee_ratio[1.00], winq_stra[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_support] adv[111] winq_stra_profit[15000000_30#_1.00_1.00_569370_341622_227748_"\
            "1.00_0.50_409800_122940_286860_1.00_0.60_437115_157361_279754_1.00_0.70_466200_195804_270396_"\
            "1.00_0.80_499035_239536_259499_1.00_0.90_532080_287323_244757#1_0.50_27320#0.50]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


        
    def test_winq_support_profit4(self):
        """
        在线利润 上抬策略
        """
        ### 开关
        confdict = {\
                "DYNC_bes_compet_boost_abcs": "1",
                "DYNC_enable_bes_compet_vivo_log": "1",
                "DYNC_enable_print_crowd_bid_info_to_asplog": "1",
                "DYNC_bes_shop_increase_ratio": "1",
                "DYNC_increase_ratios_into_simu_log": "1",
                "DYNC_increase_ratio_into_proxy": "1",
                "DYNC_bes_close_personal_mode": "1",
                "DYNC_add_adx_trans": "1",
                "DYNC_enable_adx_media_attribute": "1",
                "DYNC_enable_as_fill_apk_name": "1",
                "DYNC_enable_apk_name_pv_filter": "1",
                "DYNC_enable_bes_mvp_budget": "1",
                "DYNC_enable_winq_list":"1",
                "DYNC_component_mt": 1,
                "DYNC_add_bes_cache": 1,
                "DYNC_fix_qimao_cache": 1,
                "DYNC_enable_redis": 1,
                "DYNC_notice_add_tu_appsid_fix": 1,
                "DYNC_add_litesearch_redis_module": 1,
                "DYNC_enable_check_bes_request_feeddnnbesq_status": 1,
                "DYNC_enable_add_bes_orig_ctrq_to_asp_log": 1,
                "DYNC_enable_cache_with_bs_roiq":1,
                "DYNC_ctcvrq_value_from_bs":1,
                "DYNC_enable_bes_remaindeeproiq_framework":1,
                "DYNC_enable_bes_winq_request":1,
                "DYNC_enable_winq_info_asp":"1",
                "DYNC_enable_coef_winq_asp":"1",
                "DYNC_bes_winq_support_profit":"1",
                "DYNC_bes_winq_support_online_profit":"1",
                "DYNC_enable_init_ee_ratio":"1"
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models", "new_predict_phases[phase_name=unified_p" \
                "redict_phase].models[model_name=feedasq].enabled", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_clear_user_lbs_feature", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_get_crowdpackage_appinfo", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_cuid_visit_mode", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_record_visit_mode", "1")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
            "gid_conf[gid=43].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_q_info_from_cache].alive", 1)
        

        # imas_tester
        appinfo = "[{'score':'0.0','id':'fa21c9b05ac4aac953c2912e5c1f6a90'}," \
                    "{'score':'0.0','id':'64680f396de48bfc4e97367589838288'}]"
        crowd_package_ids = "['1134065','1167717']"
        increase_ratios = "['com.kuaishou.nebula:2.00000','com.smile.gifmaker:3.00000']"
        mt_group = "[{'mt':'16515','size_group':[{'width':'640','height':'320'}]}]"
        confdict_1 = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":3,
            "req_print":"cuid:A377367517B4C7570DE8A5B1EB191DD2;",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"mt_group\", \"value\":\"%s\"},"
                "{\"key\":\"fenrun_1288\", \"value_list\":["
                    "{\"key\": \"tu\", \"value\": \"1288_tu\"},"
                    "{\"key\": \"app_sid\", \"value\": \"1288_appsid\"}]},"
                "{\"key\":\"pic_width\",\"value\":\"1280\"},"
                "{\"key\":\"pic_height\", \"value\":\"720\"},"
                "{\"key\":\"video_vid\",\"value\":\"88888888\"},"
                "{\"key\":\"dislike_no_dsp\",\"value\":\"1\"},"
                "{\"key\":\"video_time_length\",\"value\":\"200\"},"
                "{\"key\":\"cmode\",\"value\":\"0\"},"
                "{\"key\":\"privacy_auth\",\"value\":\"2\"},"
                "{\"key\":\"crowdStatus\",\"value\":\"1\"},"
                "{\"key\":\"increase_ratios\",\"value\":\"%s\"},"
                "{\"key\":\"crowdPackageIds\",\"value\":\"%s\"},"
                "{\"key\":\"appInfo\",\"value\":\"%s\"}]}" % (mt_group, increase_ratios, crowd_package_ids, appinfo)
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict_1)

        bes_winq_xbox_data = [
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"100"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"200"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"300"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"4"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"5"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"6"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"7"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"8"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"9"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"10"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"11"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"12"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"13"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"14"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"15"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"16"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"17"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"18"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"19"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"20"
                }
            },
        ]


        for i in range(265):
            bes_winq_xbox_data = bes_winq_xbox_data + [ {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"100"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"200"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"300"
                }
            }]
            for m in range(1, 3):
                bes_winq_xbox_data = bes_winq_xbox_data + [ {
                        "status":"0",
                        "result_status":"0",
                        "result":{
                        "weight_lr_person":str(m + i * 2)
                        }
                } ]


        mapperdata1 = FeedAsXboxStubData()
        mapperdata1.setBesWinqAwareXbox_MapperData(len(bes_winq_xbox_data), bes_winq_xbox_data)
        self.t.xboxstub.setMapper(mapperdata1)

        results_winq = [{"instance_error_no": 0, "instance_results": \
            [{"q_error_no": 0, "q_name": "bes_winq", "q": 0.007777, "pv": 1, "is_pv_conf": False}]}]
        # set deeproiq general
        results_general = [{"instance_error_no": 0, "instance_results": \
            [{"q_error_no": 0, "q_name": "feedroiq_deep_general", "q": 0.008888, "pv": 1, "is_pv_conf": False}]}]

        self.t.new_predictor_stub.setFeedRoiqDeepGeneralData(results_general)
        self.t.new_predictor_stub.setBesWinqData(results_winq)


        ### 广告
        ###### 广告桩
        feedbsdata = FeedAsFeedProxyStubData()
        update = [\
            ### ocpc广告
            {"idea_id":111, "unit_id":111, "plan_id":111, "user_id":111, \
                    "match_type": 0, "mining_type": 22, \
                    "bid":4200, "bid_type":1, "q_value":100000, "ocpc_level":2, "ocpc_bid":10000, \
                    "trans_type":4, "ad_lib_src":4, "roi_q_value":8000, \
                    "general_trans_info":{"trans_id":1, "is_ocpc_deep":True, \
                    "deep_trans_type":27, "deep_ocpc_bid":40000}}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        
        ### 词表
        bes_winq_support_dict = BesWinqSupportDict()
        bes_winq_support_dict.append(**{"dim": 1, "adv_key":"111", "media_key": "1288_tu", 
            "boost_winq_info":"[\t1\t150000000\t1.1\t1.2\t10\t]"})
        bes_winq_support_dict.append(**{"dim": 4, "adv_key":"*", "media_key": "1288_tu", 
            "boost_winq_info":"[\t1\t150000000\t1.1\t1.2\t10\t]"})
        bes_winq_support_dict.append(**{"dim": 5, "adv_key":"*", "media_key": "1288_appsid", 
            "boost_winq_info":"[\t1\t150000000\t1.1\t1.2\t10\t]"})
        bes_winq_support_dict.append(**{"dim": 6, "adv_key":"*", "media_key": "700", 
            "boost_winq_info":"[\t1\t150000000\t1.1\t1.2\t10\t]"})
        self.t.feedas.setReloadFile(BesWinqSupportDict, bes_winq_support_dict)


        bes_winq_support_profit_dict = BesWinqSupportProfitDict()
        bes_winq_support_profit_dict.append(**{"dim": 6, "media_key": "700", "user_id": 0, 
            "mining_type": -2, "boost_winq_profit_info":"[\t1\t500000000\t3\t0.9\t30000\t1.1\t1.1\t10\t]"})
        self.t.feedas.setReloadFile(BesWinqSupportProfitDict, bes_winq_support_profit_dict)

        bes_winq_online_profit_dict = BesWinqOnlineProfitDict()
        bes_winq_online_profit_dict.append(**{"dim": 6, "media_key": "700", "user_id": 0, 
            "mining_type": -2, "boost_online_profit_info":"[\t1\t500000000\t0.6\t3\t0.9\t1.2\t1.6\t1.6\t0.98\t]"})
        self.t.feedas.setReloadFile(BesWinqOnlineProfitDict, bes_winq_online_profit_dict)
        

        #### ctrq
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":111, "ctrq":100000})
        idea_ctrq_dict.append(**{"idea_id":222, "ctrq":100000})
        idea_ctrq_dict.append(**{"idea_id":333, "ctrq":100000})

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

        exp_str = "[bes_winq_handler] adv[111] winq[7777]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


        ##### 测试bes_winq_extract插件
        exp_str = "[bes_winq_extract] adv[111] origin_winq[7777]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_extract] adv[111] ori_cpm is [15000000], coefficient is [1.100000], "\
                "tmp_ad_cpm is [16500002.000000], find bes_ecpm_bucket[267], ori_winq is [0.007777], "\
                "winq_aware_weight is [1.616211], new_winq is [0.037958]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "[bes_winq_extract] adv[111] ori_cpm is [15000000], coefficient is [2.100000], "\
                "tmp_ad_cpm is [31500002.000000], find bes_ecpm_bucket[268], ori_winq is [0.007777], "\
                "winq_aware_weight is [1.620117], new_winq is [0.038101]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_extract] winq_base set: adv[111] set winq_base[37958]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_extract] winq_list seek: adv[111] coefficient[1.00], winq_aware[37958]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_extract] winq_list seek: adv[111] coefficient[2.10], winq_aware[38101]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        ##### 测试bes_winq_support插件
        exp_str = "[bes_winq_support] adv[111] seek BesWinqOnlineProfitDict, set tac_ratio[0.60], tag[3], "\
            "down_adcpm_ratio[0.90], increase_profit_ratio[1.20], up_adcpm_ratio[1.60], "\
            "up_price_ratio[1.60], decrease_profit_ratio[0.98]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[calc_online_profit] calc_online_profit->adv[111], bid_type[1] ocpc_level[2] ocpm_level[0] "\
            "charge_mode[0], ad_cpm_ratio[1.0000], cur_winq[37958], used_price_ratio[1.1000], "\
            "used_adcpm_ratio[1.0000], so get ori_adcpm[15000000], income[626307], outcome[375784], profit[250523]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[calc_online_profit] calc_online_profit->adv[111], bid_type[1] ocpc_level[2] ocpm_level[0] "\
            "charge_mode[0], ad_cpm_ratio[1.0000], cur_winq[38101], used_price_ratio[1.6000], "\
            "used_adcpm_ratio[1.1250], so get ori_adcpm[15000000], income[914424], outcome[617236], profit[297188]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_support] adv[111] max_coeffcient[1.60], and set up_adcpm_ratio[1.00] "\
            "and up_price_ratio[1.60], price[30], and ad_cpm_ratio[1.0000] before multiple"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_support] adv[111] price[48], and ad_cpm_ratio[1.0000] after "\
            "multiple with up_adcpm_ratio[1.00] and up_price_ratio[1.60], winq_stra[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_support] adv[111] winq_stra_profit[15000000_30#_1.00_1.00_569370_341622_227748_"\
            "1.00_0.90_532080_287323_244757_1.00_1.00_569370_341622_227748_1.10_1.00_626307_375784_250523_"\
            "1.20_1.00_683244_409946_273298_1.30_1.00_740181_444108_296073_1.40_1.00_797118_478270_318848_"\
            "1.50_1.00_854055_512433_341622_1.60_1.00_914424_548654_365770_1.60_1.06_914424_582945_331479_"\
            "1.60_1.13_914424_617236_297188_1.60_1.19_914424_651527_262897_1.60_1.25_914424_685818_228606_"\
            "1.60_1.31_914424_720109_194315_1.60_1.38_914424_754399_160025_1.60_1.44_914424_788690_125734_"\
            "1.60_1.50_914424_822981_91443_1.60_1.56_914424_857272_57152#2_1.60_38101#1.00_1.60]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_winq_support_survival(self):
        """
        test_winq_support_survival
        """
        ### 开关
        confdict = {\
                "DYNC_bes_compet_boost_abcs": "1",
                "DYNC_enable_bes_compet_vivo_log": "1",
                "DYNC_enable_print_crowd_bid_info_to_asplog": "1",
                "DYNC_bes_shop_increase_ratio": "1",
                "DYNC_increase_ratios_into_simu_log": "1",
                "DYNC_increase_ratio_into_proxy": "1",
                "DYNC_bes_close_personal_mode": "1",
                "DYNC_add_adx_trans": "1",
                "DYNC_enable_adx_media_attribute": "1",
                "DYNC_enable_as_fill_apk_name": "1",
                "DYNC_enable_apk_name_pv_filter": "1",
                "DYNC_enable_bes_mvp_budget": "1",
                "DYNC_enable_winq_list":"1",
                "DYNC_component_mt": 1,
                "DYNC_add_bes_cache": 1,
                "DYNC_fix_qimao_cache": 1,
                "DYNC_enable_redis": 1,
                "DYNC_notice_add_tu_appsid_fix": 1,
                "DYNC_add_litesearch_redis_module": 1,
                "DYNC_enable_check_bes_request_feeddnnbesq_status": 1,
                "DYNC_enable_add_bes_orig_ctrq_to_asp_log": 1,
                "DYNC_enable_cache_with_bs_roiq":1,
                "DYNC_ctcvrq_value_from_bs":1,
                "DYNC_enable_bes_remaindeeproiq_framework":1,
                "DYNC_enable_bes_winq_request":1,
                "DYNC_enable_winq_info_asp":"1",
                "DYNC_enable_coef_winq_asp":"1",
                "DYNC_enable_bes_winq_adx":"1",
                "DYNC_enable_bes_winq_param2":"1",
                "DYNC_enable_winq_use_continuous_feature":"1",
                "DYNC_enable_bes_winq_update_request": "1",
                "DYNC_enable_bes_winq_for_survival": "1",
                "DYNC_enable_winq_to_adx": "1",
                "DYNC_enable_survival_winq_to_adx": "1"
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models", "new_predict_phases[phase_name=unified_p" \
                "redict_phase].models[model_name=feedasq].enabled", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_clear_user_lbs_feature", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_get_crowdpackage_appinfo", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_cuid_visit_mode", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_record_visit_mode", "1")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
            "gid_conf[gid=43].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_q_info_from_cache].alive", 1)
        

        # imas_tester
        appinfo = "[{'score':'0.0','id':'fa21c9b05ac4aac953c2912e5c1f6a90'}," \
                    "{'score':'0.0','id':'64680f396de48bfc4e97367589838288'}]"
        crowd_package_ids = "['1134065','1167717']"
        increase_ratios = "['com.kuaishou.nebula:2.00000','com.smile.gifmaker:3.00000']"
        mt_group = "[{'mt':'16515','size_group':[{'width':'640','height':'320'}]}]"
        confdict_1 = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":3,
            "req_print":"cuid:A377367517B4C7570DE8A5B1EB191DD2;",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"mt_group\", \"value\":\"%s\"},"
                "{\"key\":\"fenrun_1288\", \"value_list\":["
                    "{\"key\": \"tu\", \"value\": \"1288_tu\"},"
                    "{\"key\": \"app_sid\", \"value\": \"1288_appsid\"}]},"
                "{\"key\":\"pic_width\",\"value\":\"1280\"},"
                "{\"key\":\"pic_height\", \"value\":\"720\"},"
                "{\"key\":\"video_vid\",\"value\":\"88888888\"},"
                "{\"key\":\"dislike_no_dsp\",\"value\":\"1\"},"
                "{\"key\":\"video_time_length\",\"value\":\"200\"},"
                "{\"key\":\"cmode\",\"value\":\"0\"},"
                "{\"key\":\"privacy_auth\",\"value\":\"2\"},"
                "{\"key\":\"crowdStatus\",\"value\":\"1\"},"
                "{\"key\":\"increase_ratios\",\"value\":\"%s\"},"
                "{\"key\":\"crowdPackageIds\",\"value\":\"%s\"},"
                "{\"key\":\"appInfo\",\"value\":\"%s\"}]}" % (mt_group, increase_ratios, crowd_package_ids, appinfo)
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict_1)

        bes_winq_xbox_data = [
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"100"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"200"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"300"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"4"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"5"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"6"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"7"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"8"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"9"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"10"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"11"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"12"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"13"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"14"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"15"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"16"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"17"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"18"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"19"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"20"
                }
            },
        ]


        for i in range(96):
            bes_winq_xbox_data = bes_winq_xbox_data + [ {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"100"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"200"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"300"
                }
            }]
            for m in range(1, 3):
                bes_winq_xbox_data = bes_winq_xbox_data + [ {
                        "status":"0",
                        "result_status":"0",
                        "result":{
                        "weight_lr_person":str(m + i * 2)
                        }
                } ]


        mapperdata1 = FeedAsXboxStubData()
        mapperdata1.setBesWinqAwareXbox_MapperData(len(bes_winq_xbox_data), bes_winq_xbox_data)
        self.t.xboxstub.setMapper(mapperdata1)

        results_winq = [{"instance_error_no": 0, "instance_results": \
            [{"q_error_no": 0, "q_name": "bes_winq_adx", "q": 0.007777, "pv": 1, "is_pv_conf": False,
                "reserved": '{"embedding":[0.1, 0.2, 0.99, 0.992]}'},
            {"q_error_no": 0, "q_name": "bes_winq_param2", "q": 0.00666, "pv": 1, "is_pv_conf": False}]}]
        # set deeproiq general
        results_general = [{"instance_error_no": 0, "instance_results": \
            [{"q_error_no": 0, "q_name": "feedroiq_deep_general", "q": 0.008888, "pv": 1, "is_pv_conf": False}]}]

        self.t.new_predictor_stub.setFeedRoiqDeepGeneralData(results_general)
        self.t.new_predictor_stub.setBesWinqAdxData(results_winq)


        ### 广告
        ###### 广告桩
        feedbsdata = FeedAsFeedProxyStubData()
        update = [\
            ### ocpc广告
            {"idea_id":111, "unit_id":111, "plan_id":111, "user_id":111, \
                    "match_type": 0, "mining_type": 22, \
                    "bid":4200, "bid_type":1, "q_value":100000, "ocpc_level":2, "ocpc_bid":10000, \
                    "trans_type":4, "ad_lib_src":4, "roi_q_value":8000, \
                    "general_trans_info":{"trans_id":1, "is_ocpc_deep":True, \
                    "deep_trans_type":27, "deep_ocpc_bid":40000}}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        
        ### 词表
        bes_winq_support_dict = BesWinqSupportDict()
        bes_winq_support_dict.append(**{"dim": 1, "adv_key":"111", "media_key": "1288_tu", 
            "boost_winq_info":"[\t1\t150000000\t1.1\t1.2\t10\t]"})
        bes_winq_support_dict.append(**{"dim": 4, "adv_key":"*", "media_key": "1288_tu", 
            "boost_winq_info":"[\t1\t150000000\t1.1\t1.2\t10\t]"})
        bes_winq_support_dict.append(**{"dim": 5, "adv_key":"*", "media_key": "1288_appsid", 
            "boost_winq_info":"[\t1\t150000000\t1.1\t1.2\t10\t]"})
        bes_winq_support_dict.append(**{"dim": 6, "adv_key":"*", "media_key": "700", 
            "boost_winq_info":"[\t1\t150000000\t1.1\t1.2\t10\t]"})
        self.t.feedas.setReloadFile(BesWinqSupportDict, bes_winq_support_dict)
        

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

        exp_str = "[set_request_winq] cmatch [700] hit BesWinqRequestNewDict whitelist, brand [2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_handler] bes_winq survival_model_res:[4]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_handler] survival_model_res[0] value[0.100000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_handler] winq_survival_model_res[0] value[100000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_extract] winq_list emplace_back: adv[111] coefficient[1.00], winq_aware[200000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_extract] winq_list emplace_back: adv[111] coefficient[1.30], winq_aware[200000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[set_bes_winq_params] adv[111] winq_survival_model_res size[4], survival_winq_list size[3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[pack_asp_res_query_level] winq_list push back [990000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_winq_support_survival_soft_bucket(self):
        """
        test_winq_support_survival
        """
        ### 开关
        confdict = {\
                "DYNC_bes_compet_boost_abcs": "1",
                "DYNC_enable_bes_compet_vivo_log": "1",
                "DYNC_enable_print_crowd_bid_info_to_asplog": "1",
                "DYNC_bes_shop_increase_ratio": "1",
                "DYNC_increase_ratios_into_simu_log": "1",
                "DYNC_increase_ratio_into_proxy": "1",
                "DYNC_bes_close_personal_mode": "1",
                "DYNC_add_adx_trans": "1",
                "DYNC_enable_adx_media_attribute": "1",
                "DYNC_enable_as_fill_apk_name": "1",
                "DYNC_enable_apk_name_pv_filter": "1",
                "DYNC_enable_bes_mvp_budget": "1",
                "DYNC_enable_winq_list":"1",
                "DYNC_component_mt": 1,
                "DYNC_add_bes_cache": 1,
                "DYNC_fix_qimao_cache": 1,
                "DYNC_enable_redis": 1,
                "DYNC_notice_add_tu_appsid_fix": 1,
                "DYNC_add_litesearch_redis_module": 1,
                "DYNC_enable_check_bes_request_feeddnnbesq_status": 1,
                "DYNC_enable_add_bes_orig_ctrq_to_asp_log": 1,
                "DYNC_enable_cache_with_bs_roiq":1,
                "DYNC_ctcvrq_value_from_bs":1,
                "DYNC_enable_bes_remaindeeproiq_framework":1,
                "DYNC_enable_bes_winq_request":1,
                "DYNC_enable_winq_info_asp":"1",
                "DYNC_enable_coef_winq_asp":"1",
                "DYNC_enable_bes_winq_adx":"1",
                "DYNC_enable_bes_winq_param2":"1",
                "DYNC_enable_winq_use_continuous_feature":"1",
                "DYNC_enable_bes_winq_update_request": "1",
                "DYNC_enable_bes_winq_for_survival": "1",
                "DYNC_enable_winq_to_adx": "1",
                "DYNC_enable_survival_winq_to_adx": "1",
                "DYNC_enable_bes_winq_survival_model_soft_bucket": "1",
                "DYNC_enable_bes_winq_survival_model_bucket_multiplex": "1",
                "DYNC_enable_survival_winq_to_adx_update" : "1"
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models", "new_predict_phases[phase_name=unified_p" \
                "redict_phase].models[model_name=feedasq].enabled", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_clear_user_lbs_feature", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_get_crowdpackage_appinfo", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_cuid_visit_mode", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_record_visit_mode", "1")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
            "gid_conf[gid=43].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_q_info_from_cache].alive", 1)
        

        # imas_tester
        appinfo = "[{'score':'0.0','id':'fa21c9b05ac4aac953c2912e5c1f6a90'}," \
                    "{'score':'0.0','id':'64680f396de48bfc4e97367589838288'}]"
        crowd_package_ids = "['1134065','1167717']"
        increase_ratios = "['com.kuaishou.nebula:2.00000','com.smile.gifmaker:3.00000']"
        mt_group = "[{'mt':'16515','size_group':[{'width':'640','height':'320'}]}]"
        confdict_1 = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":3,
            "req_print":"cuid:A377367517B4C7570DE8A5B1EB191DD2;",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"mt_group\", \"value\":\"%s\"},"
                "{\"key\":\"fenrun_1288\", \"value_list\":["
                    "{\"key\": \"tu\", \"value\": \"1288_tu\"},"
                    "{\"key\": \"app_sid\", \"value\": \"1288_appsid\"}]},"
                "{\"key\":\"pic_width\",\"value\":\"1280\"},"
                "{\"key\":\"pic_height\", \"value\":\"720\"},"
                "{\"key\":\"video_vid\",\"value\":\"88888888\"},"
                "{\"key\":\"dislike_no_dsp\",\"value\":\"1\"},"
                "{\"key\":\"video_time_length\",\"value\":\"200\"},"
                "{\"key\":\"cmode\",\"value\":\"0\"},"
                "{\"key\":\"privacy_auth\",\"value\":\"2\"},"
                "{\"key\":\"crowdStatus\",\"value\":\"1\"},"
                "{\"key\":\"increase_ratios\",\"value\":\"%s\"},"
                "{\"key\":\"crowdPackageIds\",\"value\":\"%s\"},"
                "{\"key\":\"appInfo\",\"value\":\"%s\"}]}" % (mt_group, increase_ratios, crowd_package_ids, appinfo)
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict_1)

        bes_winq_xbox_data = [
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"100"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"200"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"300"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"4"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"5"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"6"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"7"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"8"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"9"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"10"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"11"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"12"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"13"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"14"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"15"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"16"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"17"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"18"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"19"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"20"
                }
            },
        ]


        for i in range(96):
            bes_winq_xbox_data = bes_winq_xbox_data + [ {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"100"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"200"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"300"
                }
            }]
            for m in range(1, 3):
                bes_winq_xbox_data = bes_winq_xbox_data + [ {
                        "status":"0",
                        "result_status":"0",
                        "result":{
                        "weight_lr_person":str(m + i * 2)
                        }
                } ]


        mapperdata1 = FeedAsXboxStubData()
        mapperdata1.setBesWinqAwareXbox_MapperData(len(bes_winq_xbox_data), bes_winq_xbox_data)
        self.t.xboxstub.setMapper(mapperdata1)

        results_winq = [{"instance_error_no": 0, "instance_results": \
            [{"q_error_no": 0, "q_name": "bes_winq_adx", "q": 0.007777, "pv": 1, "is_pv_conf": False,
                "reserved": '{"embedding":[0.1, 0.2, 0.99, 0.992]}'},
            {"q_error_no": 0, "q_name": "bes_winq_param2", "q": 0.00666, "pv": 1, "is_pv_conf": False}]}]
        # set deeproiq general
        results_general = [{"instance_error_no": 0, "instance_results": \
            [{"q_error_no": 0, "q_name": "feedroiq_deep_general", "q": 0.008888, "pv": 1, "is_pv_conf": False}]}]

        self.t.new_predictor_stub.setFeedRoiqDeepGeneralData(results_general)
        self.t.new_predictor_stub.setBesWinqAdxData(results_winq)


        ### 广告
        ###### 广告桩
        feedbsdata = FeedAsFeedProxyStubData()
        update = [\
            ### ocpc广告
            {"idea_id":111, "unit_id":111, "plan_id":111, "user_id":111, \
                    "match_type": 0, "mining_type": 22, \
                    "bid":4200, "bid_type":1, "q_value":100000, "ocpc_level":2, "ocpc_bid":10000, \
                    "trans_type":4, "ad_lib_src":4, "roi_q_value":8000, \
                    "general_trans_info":{"trans_id":1, "is_ocpc_deep":True, \
                    "deep_trans_type":27, "deep_ocpc_bid":40000}}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        
        ### 词表
        bes_winq_support_dict = BesWinqSupportDict()
        bes_winq_support_dict.append(**{"dim": 1, "adv_key":"111", "media_key": "1288_tu", 
            "boost_winq_info":"[\t1\t150000000\t1.1\t1.2\t10\t]"})
        bes_winq_support_dict.append(**{"dim": 4, "adv_key":"*", "media_key": "1288_tu", 
            "boost_winq_info":"[\t1\t150000000\t1.1\t1.2\t10\t]"})
        bes_winq_support_dict.append(**{"dim": 5, "adv_key":"*", "media_key": "1288_appsid", 
            "boost_winq_info":"[\t1\t150000000\t1.1\t1.2\t10\t]"})
        bes_winq_support_dict.append(**{"dim": 6, "adv_key":"*", "media_key": "700", 
            "boost_winq_info":"[\t1\t150000000\t1.1\t1.2\t10\t]"})
        self.t.feedas.setReloadFile(BesWinqSupportDict, bes_winq_support_dict)
        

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

        exp_str = "[set_request_winq] cmatch [700] hit BesWinqRequestNewDict whitelist, brand [2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_handler] bes_winq survival_model_res:[4]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_handler] survival_model_res[0] value[0.100000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_handler] winq_survival_model_res[0] value[100000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[generate_winq_bucket_adx_new] x is [7500] res is [1], bucket_left is [2000], bucket_right is [20000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[generate_winq_bucket_adx_new] final_q is [130555], qleft is [0.100000], qright is [0.200000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_extract] tmp_ad_cpm[7500000.000000], q is [130555]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[pack_asp_res_query_level] winq set survival_bucket_key [2_700]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def test_winq_support_profit_adjust(self):
        """
        在线利润 下压策略
        """
        ### 开关
        confdict = {\
                "DYNC_bes_compet_boost_abcs": "1",
                "DYNC_enable_bes_compet_vivo_log": "1",
                "DYNC_enable_print_crowd_bid_info_to_asplog": "1",
                "DYNC_bes_shop_increase_ratio": "1",
                "DYNC_increase_ratios_into_simu_log": "1",
                "DYNC_increase_ratio_into_proxy": "1",
                "DYNC_bes_close_personal_mode": "1",
                "DYNC_add_adx_trans": "1",
                "DYNC_enable_adx_media_attribute": "1",
                "DYNC_enable_as_fill_apk_name": "1",
                "DYNC_enable_apk_name_pv_filter": "1",
                "DYNC_enable_bes_mvp_budget": "1",
                "DYNC_enable_winq_list":"1",
                "DYNC_component_mt": 1,
                "DYNC_add_bes_cache": 1,
                "DYNC_fix_qimao_cache": 1,
                "DYNC_enable_redis": 1,
                "DYNC_notice_add_tu_appsid_fix": 1,
                "DYNC_add_litesearch_redis_module": 1,
                "DYNC_enable_check_bes_request_feeddnnbesq_status": 1,
                "DYNC_enable_add_bes_orig_ctrq_to_asp_log": 1,
                "DYNC_enable_cache_with_bs_roiq":1,
                "DYNC_ctcvrq_value_from_bs":1,
                "DYNC_enable_bes_remaindeeproiq_framework":1,
                "DYNC_enable_bes_winq_request":1,
                "DYNC_enable_winq_info_asp":"1",
                "DYNC_enable_coef_winq_asp":"1",
                "DYNC_bes_winq_support_profit":"1",
                "DYNC_bes_winq_support_online_profit":"1",
                "DYNC_enable_init_ee_ratio":"1",
                "DYNC_enable_online_profit_adjust":"1",
                "DYNC_bes_adv_adcpm_ratio_switch":"1",
                "DYNC_enable_adcpm_flow_type":"1",
                "DYNC_enable_bes_tu_type_asp_log":"1",
                "DYNC_bes_third_adx_adcpm_ratio":"1",
                "DYNC_enable_winq_fc_support":"1"
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models", "new_predict_phases[phase_name=unified_p" \
                "redict_phase].models[model_name=feedasq].enabled", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_clear_user_lbs_feature", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_get_crowdpackage_appinfo", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_cuid_visit_mode", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_record_visit_mode", "1")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
            "gid_conf[gid=43].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_q_info_from_cache].alive", 1)
        

        # imas_tester
        appinfo = "[{'score':'0.0','id':'fa21c9b05ac4aac953c2912e5c1f6a90'}," \
                    "{'score':'0.0','id':'64680f396de48bfc4e97367589838288'}]"
        crowd_package_ids = "['1134065','1167717']"
        increase_ratios = "['com.kuaishou.nebula:2.00000','com.smile.gifmaker:3.00000']"
        mt_group = "[{'mt':'16515','size_group':[{'width':'640','height':'320'}]}]"
        confdict_1 = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":3,
            "req_print":"cuid:A377367517B4C7570DE8A5B1EB191DD2;",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"mt_group\", \"value\":\"%s\"},"
                "{\"key\":\"fenrun_1288\", \"value_list\":["
                    "{\"key\": \"tu\", \"value\": \"1288_tu\"},"
                    "{\"key\": \"app_sid\", \"value\": \"1288_appsid\"}]},"
                "{\"key\":\"pic_width\",\"value\":\"1280\"},"
                "{\"key\":\"pic_height\", \"value\":\"720\"},"
                "{\"key\":\"video_vid\",\"value\":\"88888888\"},"
                "{\"key\":\"dislike_no_dsp\",\"value\":\"1\"},"
                "{\"key\":\"video_time_length\",\"value\":\"200\"},"
                "{\"key\":\"cmode\",\"value\":\"0\"},"
                "{\"key\":\"privacy_auth\",\"value\":\"2\"},"
                "{\"key\":\"crowdStatus\",\"value\":\"1\"},"
                "{\"key\":\"increase_ratios\",\"value\":\"%s\"},"
                "{\"key\":\"crowdPackageIds\",\"value\":\"%s\"},"
                "{\"key\":\"appInfo\",\"value\":\"%s\"}]}" % (mt_group, increase_ratios, crowd_package_ids, appinfo)
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict_1)

        bes_winq_xbox_data = [
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"100"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"200"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"300"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"4"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"5"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"6"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"7"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"8"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"9"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"10"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"11"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"12"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"13"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"14"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"15"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"16"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"17"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"18"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"19"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"20"
                }
            },
        ]


        for i in range(265):
            bes_winq_xbox_data = bes_winq_xbox_data + [ {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"100"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"200"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"300"
                }
            }]
            for m in range(1, 3):
                bes_winq_xbox_data = bes_winq_xbox_data + [ {
                        "status":"0",
                        "result_status":"0",
                        "result":{
                        "weight_lr_person":str(m + i * 2)
                        }
                } ]


        mapperdata1 = FeedAsXboxStubData()
        mapperdata1.setBesWinqAwareXbox_MapperData(len(bes_winq_xbox_data), bes_winq_xbox_data)
        self.t.xboxstub.setMapper(mapperdata1)

        results_winq = [{"instance_error_no": 0, "instance_results": \
            [{"q_error_no": 0, "q_name": "bes_winq", "q": 0.007777, "pv": 1, "is_pv_conf": False}]}]
        # set deeproiq general
        results_general = [{"instance_error_no": 0, "instance_results": \
            [{"q_error_no": 0, "q_name": "feedroiq_deep_general", "q": 0.008888, "pv": 1, "is_pv_conf": False}]}]

        self.t.new_predictor_stub.setFeedRoiqDeepGeneralData(results_general)
        self.t.new_predictor_stub.setBesWinqData(results_winq)


        ### 广告
        ###### 广告桩
        feedbsdata = FeedAsFeedProxyStubData()
        update = [\
            ### ocpc广告
            {"idea_id":111, "unit_id":111, "plan_id":111, "user_id":111, \
                    "match_type": 0, "mining_type": 22, \
                    "bid":4200, "bid_type":1, "q_value":100000, "ocpc_level":2, "ocpc_bid":10000, \
                    "trans_type":4, "ad_lib_src":4, "roi_q_value":8000, \
                    "general_trans_info":{"trans_id":1, "is_ocpc_deep":True, \
                    "deep_trans_type":27, "deep_ocpc_bid":40000}}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        
        ### 词表
        bes_winq_support_dict = BesWinqSupportDict()
        bes_winq_support_dict.append(**{"dim": 1, "adv_key":"111", "media_key": "1288_tu", 
            "boost_winq_info":"[\t1\t150000000\t1.1\t1.2\t10\t]"})
        bes_winq_support_dict.append(**{"dim": 4, "adv_key":"*", "media_key": "1288_tu", 
            "boost_winq_info":"[\t1\t150000000\t1.1\t1.2\t10\t]"})
        bes_winq_support_dict.append(**{"dim": 5, "adv_key":"*", "media_key": "1288_appsid", 
            "boost_winq_info":"[\t1\t150000000\t1.1\t1.2\t10\t]"})
        bes_winq_support_dict.append(**{"dim": 6, "adv_key":"*", "media_key": "700", 
            "boost_winq_info":"[\t1\t150000000\t1.1\t1.2\t10\t]"})
        self.t.feedas.setReloadFile(BesWinqSupportDict, bes_winq_support_dict)

        bes_adv_adcpm_ratio = BesAdvAdcpmRatio()
        bes_adv_adcpm_ratio.append(**{"app_sid":"1288_appsid",
            "tu":"*", "ad_cpm_ratio":0.6})
        self.t.feedas.setReloadFile(BesAdvAdcpmRatio, bes_adv_adcpm_ratio)


        bes_winq_support_profit_dict = BesWinqSupportProfitDict()
        bes_winq_support_profit_dict.append(**{"dim": 6, "media_key": "700", "user_id": 0, 
            "mining_type": -2, "boost_winq_profit_info":"[\t1\t500000000\t3\t0.9\t30000\t1.1\t1.1\t10\t]"})
        self.t.feedas.setReloadFile(BesWinqSupportProfitDict, bes_winq_support_profit_dict)

        bes_winq_online_profit_dict = BesWinqOnlineProfitDict()
        bes_winq_online_profit_dict.append(**{"dim": 6, "media_key": "700", "user_id": 0, 
            "mining_type": -2, "boost_online_profit_info":"[\t1\t500000000\t1.0\t3\t0.9\t1.2\t1.6\t1.5\t0.5\t]"})
        self.t.feedas.setReloadFile(BesWinqOnlineProfitDict, bes_winq_online_profit_dict)

        bes_winq_online_profit_adjust_dict = BesWinqOnlineProfitAdjustDict()
        bes_winq_online_profit_adjust_dict.append(**{"tu": "1288_tu", "sprice_ratio": 0.6, "up_adjust_ratio": 1.0, 
            "down_adjust_ratio": 1.0})
        self.t.feedas.setReloadFile(BesWinqOnlineProfitAdjustDict, bes_winq_online_profit_adjust_dict)

        bes_winq_support_userid_whitelist = BesWinqSupportUseridWhitelist()
        bes_winq_support_userid_whitelist.append(**{"userid": 111})
        self.t.feedas.setReloadFile(BesWinqSupportUseridWhitelist, bes_winq_support_userid_whitelist)
        

        #### ctrq
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":111, "ctrq":100000})
        idea_ctrq_dict.append(**{"idea_id":222, "ctrq":100000})
        idea_ctrq_dict.append(**{"idea_id":333, "ctrq":100000})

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

        exp_str = "[bes_winq_handler] adv[111] winq[7777]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


        ##### 测试bes_winq_extract插件
        exp_str = "[bes_winq_extract] adv[111] origin_winq[7777]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_extract] adv[111] ori_cpm is [15000000], coefficient is [1.100000], "\
                "tmp_ad_cpm is [16500002.000000], find bes_ecpm_bucket[267], ori_winq is [0.007777], "\
                "winq_aware_weight is [1.616211], new_winq is [0.037958]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "[bes_winq_extract] adv[111] ori_cpm is [15000000], coefficient is [2.100000], "\
                "tmp_ad_cpm is [31500002.000000], find bes_ecpm_bucket[268], ori_winq is [0.007777], "\
                "winq_aware_weight is [1.620117], new_winq is [0.038101]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_extract] winq_base set: adv[111] set winq_base[37958]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_extract] winq_list seek: adv[111] coefficient[1.00], winq_aware[37958]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_extract] winq_list seek: adv[111] coefficient[2.10], winq_aware[38101]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


        ##### 测试bes_winq_support插件
        exp_str = "[bes_winq_support] adv[111] seek BesWinqOnlineProfitDict, set tac_ratio[1.00], tag[3], "\
            "down_adcpm_ratio[0.90], increase_profit_ratio[1.20], up_adcpm_ratio[1.60], up_price_ratio[1.50], "\
            "decrease_profit_ratio[0.50]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_support] tu[1288_tu] seek BesWinqOnlineProfitAdjustDict, set sprice_ratio[0.60], "\
            "up_adjust_ratio[1.00], down_adjust_ratio[1.00]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_support] adv[111] seek BesWinqSupportUseridWhitelist, and set is_in_whitelist[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[calc_online_profit_adjust] calc_online_profit_adjust->adv[111], bid_type[1] ocpc_level[2] "\
            "ocpm_level[0] charge_mode[0], ad_cpm_ratio[1.0000], cur_winq[37958], used_price_ratio[1.0000], "\
            "used_adcpm_ratio[1.0000], tac_ratio[1.0000], sprice_ratio[0.6000], adjust_ratio[1.0000],"\
            "so get ori_adcpm[15000000], income[948950], outcome[569370], profit[379580]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[calc_online_profit_adjust] calc_online_profit_adjust->adv[111], bid_type[1] ocpc_level[2] "\
            "ocpm_level[0] charge_mode[0], ad_cpm_ratio[1.0000], cur_winq[38101], used_price_ratio[1.5000], "\
            "used_adcpm_ratio[1.0667], tac_ratio[1.0000], sprice_ratio[0.6000], adjust_ratio[1.0000],"\
            "so get ori_adcpm[15000000], income[1428787], outcome[914424], profit[514363]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_support] adv[111] profit[514363], decrease_profit_ratio[0.50], "\
            "so set max_coeffcient[1.60], max_winq[38101], winq_stra[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_support] ee_ratio[1.07], ee_fc_label[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # exp_str = "[bes_winq_support] adv[111] winq_stra_profit[15000000_30#@1.00_1.00_37958_1.00_0.60_948949_569370"\
        #     "@1.00_0.90_35472_1.00_0.60_886799_478872@1.00_1.00_37958_1.00_0.60_948950_569370"\
        #     "@1.10_1.00_37958_1.00_0.60_1043845_626307@1.20_1.00_37958_1.00_0.60_1138740_683244"\
        #     "@1.30_1.00_37958_1.00_0.60_1233635_740181@1.40_1.00_37958_1.00_0.60_1328530_797118"\
        #     "@1.50_1.00_37958_1.00_0.60_1423424_854055@1.50_1.07_38101_1.00_0.60_1428787_914424"\
        #     "@1.50_1.13_38101_1.00_0.60_1428787_971575@1.50_1.20_38101_1.00_0.60_1428787_1028727"\
        #     "@1.50_1.27_38101_1.00_0.60_1428787_1085878@1.50_1.33_38101_1.00_0.60_1428787_1143030"\
        #     "@1.50_1.40_38101_1.00_0.60_1428787_1200181@1.50_1.47_38101_1.00_0.60_1428787_1257333"\
        #     "@1.50_1.53_38101_1.00_0.60_1428787_1314484@1.50_1.60_38101_1.00_0.60_1428787_1371635"\
        #     "#2_1.60_38101_1.00_0.60#1.07_1.50]" 
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
    
    def test_winq_guaidian2(self):
        """
        cmatch*appsid*userid
        """
        ### 开关
        confdict = {\
                "DYNC_bes_compet_boost_abcs": "1",
                "DYNC_enable_bes_compet_vivo_log": "1",
                "DYNC_enable_print_crowd_bid_info_to_asplog": "1",
                "DYNC_bes_shop_increase_ratio": "1",
                "DYNC_increase_ratios_into_simu_log": "1",
                "DYNC_increase_ratio_into_proxy": "1",
                "DYNC_bes_close_personal_mode": "1",
                "DYNC_add_adx_trans": "1",
                "DYNC_enable_adx_media_attribute": "1",
                "DYNC_enable_as_fill_apk_name": "1",
                "DYNC_enable_apk_name_pv_filter": "1",
                "DYNC_enable_bes_mvp_budget": "1",
                "DYNC_enable_winq_list":"1",
                "DYNC_component_mt": 1,
                "DYNC_add_bes_cache": 1,
                "DYNC_fix_qimao_cache": 1,
                "DYNC_enable_redis": 1,
                "DYNC_notice_add_tu_appsid_fix": 1,
                "DYNC_add_litesearch_redis_module": 1,
                "DYNC_enable_check_bes_request_feeddnnbesq_status": 1,
                "DYNC_enable_add_bes_orig_ctrq_to_asp_log": 1,
                "DYNC_enable_cache_with_bs_roiq":1,
                "DYNC_ctcvrq_value_from_bs":1,
                "DYNC_enable_bes_remaindeeproiq_framework":1,
                "DYNC_enable_bes_winq_request":1,
                "DYNC_enable_winq_info_asp":"1",
                "DYNC_enable_winq_info_asp_v2":"1",
                "DYNC_enable_coef_winq_asp":"1",
                "DYNC_enable_bes_winq_adx":"1",
                "DYNC_enable_init_ee_ratio":"1",
                "DYNC_enable_bes_winq_param2":"1",
                "DYNC_enable_winq_use_continuous_feature":"1",
                "DYNC_enable_winq_to_adx":"1",
                "DYNC_bes_winq_limit_tu":"1",
                "DYNC_enable_winq_guaidian_stra":"1",
                "DYNC_enable_winq_adcpm_exit":"1",
                "DYNC_enable_bes_winq_new_handler":"1",
                "DYNC_enable_adjust_adv_adcpm_ratio": "1",
                "DYNC_bes_winq_support_profit":"1",
                "DYNC_bes_winq_support_online_profit":"1",
                "DYNC_enable_init_ee_ratio":"1",
                "DYNC_enable_trans_afd_acb":"1"
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models", "new_predict_phases[phase_name=unified_p" \
                "redict_phase].models[model_name=feedasq].enabled", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_clear_user_lbs_feature", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_get_crowdpackage_appinfo", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_cuid_visit_mode", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_record_visit_mode", "1")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
            "gid_conf[gid=43].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_q_info_from_cache].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]."\
                "plugin_desc[plugin_name=bes_adcpm_set_status].alive", 1)
        

        # imas_tester
        appinfo = "[{'score':'0.0','id':'fa21c9b05ac4aac953c2912e5c1f6a90'}," \
                    "{'score':'0.0','id':'64680f396de48bfc4e97367589838288'}]"
        crowd_package_ids = "['1134065','1167717']"
        increase_ratios = "['com.kuaishou.nebula:2.00000','com.smile.gifmaker:3.00000']"
        mt_group = "[{'mt':'16515','size_group':[{'width':'640','height':'320'}]}]"
        confdict_1 = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":3,
            "req_print":"cuid:A377367517B4C7570DE8A5B1EB191DD2;",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"mt_group\", \"value\":\"%s\"},"
                "{\"key\":\"fenrun_1288\", \"value_list\":["
                    "{\"key\": \"tu\", \"value\": \"1288_tu\"},"
                    "{\"key\": \"app_sid\", \"value\": \"1288_appsid\"}]},"
                "{\"key\":\"pic_width\",\"value\":\"1280\"},"
                "{\"key\":\"pic_height\", \"value\":\"720\"},"
                "{\"key\":\"video_vid\",\"value\":\"88888888\"},"
                "{\"key\":\"dislike_no_dsp\",\"value\":\"1\"},"
                "{\"key\":\"video_time_length\",\"value\":\"200\"},"
                "{\"key\":\"cmode\",\"value\":\"0\"},"
                "{\"key\":\"privacy_auth\",\"value\":\"2\"},"
                "{\"key\":\"crowdStatus\",\"value\":\"1\"},"
                "{\"key\":\"increase_ratios\",\"value\":\"%s\"},"
                "{\"key\":\"crowdPackageIds\",\"value\":\"%s\"},"
                "{\"key\":\"appInfo\",\"value\":\"%s\"}]}" % (mt_group, increase_ratios, crowd_package_ids, appinfo)
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict_1)

        bes_winq_xbox_data = [
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"100"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"200"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"300"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"4"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"5"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"6"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"7"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"8"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"9"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"10"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"11"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"12"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"13"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"14"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"15"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"16"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"17"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"18"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"19"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"20"
                }
            },
        ]


        for i in range(96):
            bes_winq_xbox_data = bes_winq_xbox_data + [ {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"100"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"200"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"300"
                }
            }]
            for m in range(1, 3):
                bes_winq_xbox_data = bes_winq_xbox_data + [ {
                        "status":"0",
                        "result_status":"0",
                        "result":{
                        "weight_lr_person":str(m + i * 2)
                        }
                } ]


        mapperdata1 = FeedAsXboxStubData()
        mapperdata1.setBesWinqAwareXbox_MapperData(len(bes_winq_xbox_data), bes_winq_xbox_data)
        self.t.xboxstub.setMapper(mapperdata1)

        results_winq = [{"instance_error_no": 0, "instance_results": \
            [{"q_error_no": 0, "q_name": "bes_winq_adx", "q": 0.985000, "pv": 1, "is_pv_conf": False},
            {"q_error_no": 0, "q_name": "bes_winq_param2", "q": 0.080000, "pv": 1, "is_pv_conf": False}]}]
        # set deeproiq general
        results_general = [{"instance_error_no": 0, "instance_results": \
            [{"q_error_no": 0, "q_name": "feedroiq_deep_general", "q": 0.008888, "pv": 1, "is_pv_conf": False}]}]

        self.t.new_predictor_stub.setFeedRoiqDeepGeneralData(results_general)
        self.t.new_predictor_stub.setBesWinqAdxData(results_winq)


        ### 广告
        ###### 广告桩
        feedbsdata = FeedAsFeedProxyStubData()
        update = [\
            ### ocpc广告
            {"idea_id":111, "unit_id":111, "plan_id":111, "user_id":111, \
                    "match_type": 0, "mining_type": 22, \
                    "bid":4200, "bid_type":1, "q_value":100000, "ocpc_level":2, "ocpc_bid":100, \
                    "trans_type":4, "ad_lib_src":4, "roi_q_value":8000, \
                    "general_trans_info":{"trans_id":1, "is_ocpc_deep":True, \
                    "deep_trans_type":27, "deep_ocpc_bid":40000}}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        
        ### 词表
        bes_winq_support_dict = BesWinqSupportDict()
        bes_winq_support_dict.append(**{"dim": 1, "adv_key":"111", "media_key": "1288_tu", 
            "boost_winq_info":"[\t1\t1500\t1.1\t1.2\t10\t]"})
        bes_winq_support_dict.append(**{"dim": 4, "adv_key":"*", "media_key": "1288_tu", 
            "boost_winq_info":"[\t1\t150000000\t1.1\t1.2\t10\t]"})
        bes_winq_support_dict.append(**{"dim": 5, "adv_key":"*", "media_key": "1288_appsid", 
            "boost_winq_info":"[\t1\t150000000\t1.1\t1.2\t10\t]"})
        bes_winq_support_dict.append(**{"dim": 6, "adv_key":"*", "media_key": "700", 
            "boost_winq_info":"[\t1\t150000000\t1.1\t1.2\t10\t]"})
        self.t.feedas.setReloadFile(BesWinqSupportDict, bes_winq_support_dict)

        bes_winq_online_profit_dict = BesWinqOnlineProfitDict()
        bes_winq_online_profit_dict.append(**{"dim": 6, "media_key": "700", "user_id": 0, 
            "mining_type": -2, "boost_online_profit_info":"[\t1\t500000000\t1.0\t3\t0.9\t1.2\t1.6\t1.0\t0.5\t]"})
        self.t.feedas.setReloadFile(BesWinqOnlineProfitDict, bes_winq_online_profit_dict)

        bes_winq_limit_tu_dict = BesWinqLimitTuDict()
        bes_winq_limit_tu_dict.append(**{"bes_tu_type": 0, "cmatch":700, "tu": "*"})
        bes_winq_limit_tu_dict.append(**{"bes_tu_type": 1, "cmatch":700, "tu": "*"})
        self.t.feedas.setReloadFile(BesWinqLimitTuDict, bes_winq_limit_tu_dict)

        bes_winq_guaidian_dict = BesWinqGuaidianDict()
        bes_winq_guaidian_dict.append(**{"cmatch": 700, "tu": "*", "c": 1.0, "extra_max_ratio":5.0})
        self.t.feedas.setReloadFile(BesWinqGuaidianDict, bes_winq_guaidian_dict)

        bes_adjust_adcpm_ratio_dict = BesAdjustAdcpmRatioDict()
        bes_adjust_adcpm_ratio_dict.append(**{"cmatch": 700, "key_1":111, "key_2":"1288_tu", "ad_lib_src":4,
            "adjust_adcpm_ratio": 0.0001})
        self.t.feedas.setReloadFile(BesAdjustAdcpmRatioDict, bes_adjust_adcpm_ratio_dict)
        

        #### ctrq
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":111, "ctrq":1000})
        idea_ctrq_dict.append(**{"idea_id":211, "ctrq":1000})
        idea_ctrq_dict.append(**{"idea_id":311, "ctrq":1000})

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

        exp_str = "[bes_winq_handler] adv[111] winq[985000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_handler] adv[111] winq_param2[80000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[set_bes_winq_params] set_bes_winq_params func in:"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[set_bes_winq_params] [before extract] adv[111] adx_winq_stra[0], "\
            "adv->winq[985000], adv->winq_param2[80000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[set_bes_winq_params] adv[111] adx_winq_stra[1], winq_param1[985000], winq_param2[80000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[set_bes_winq_params] set_bes_winq_params func out"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        #### 测试bes_winq_extract插件
        exp_str = "[bes_winq_extract] adv[111] origin_winq[985000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_extract] param1 is [4.184592], param2 is [-2.442347]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_extract] wide_side_weight is [0.021603]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_extract] winq_list seek: adv[111] coefficient[0.80], winq_aware[108177]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_extract] winq_base set: adv[111] set winq_base[153908]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_extract] cmatch[700], tu[1288_tu], bes_adcpm_flow_type[1], adx_winq_stra[1],"\
            " winq_param1[985000], winq_param2[80000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_extract] adv[111] a[4.1846], b[-2.4423], c[1.0000], left_guaidian[0.4818], "\
            "right_guaidian[0.6856], center[0.5837]left_cpm[3032], right_cpm[4847], center_cpm[3834], "\
            "adv->ad_cpm[1500], extra_max_ratio[5.0000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_support] [enable_winq_adcpm_exit] adv[111] adcpm_before_winq[1500]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_extract] seek BesWinqGuaidianDict, and get c[1.0000], extra_max_ratio[5.0000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_support] adv[111] extra_adcpm_ratio[1.0000] all_max_coeffcient[1.5000],"\
            " extra_max_ratio[5.0000] before calc extra_adcpm_ratio"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_support] adv[111] extra_adcpm_ratio[3.3333] extra_adcpm[7499], "\
            "left_cpm[3032], center_cpm[3834]adv->ad_cpm[2250] before calc extra adcpm_ratio"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_support] adv[111] extra_adcpm_ratio[3.3333] extra_adcpm[7499], "\
            "left_cpm[3032], center_cpm[3834]adv->ad_cpm[2250] after calc extra adcpm_ratio"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[calc_bes_adcpm] calc_bes_adcpm->adv[111], bid_type[1] ocpc_level[2] "\
            "ocpm_level[0] charge_mode[0], ad_cpm_ratio[0.00] price[30] ctrq[500000] ad_cpm[3834]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "3032_4847_3834_5.00_3.33_7499_0.0003"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_winq_adcpm_bucket_adjust(self):
        """
        报价分桶调整tac + 小于winq阈值的扶持系数去掉
        """
        ### 开关
        confdict = {\
                "DYNC_bes_compet_boost_abcs": "1",
                "DYNC_enable_bes_compet_vivo_log": "1",
                "DYNC_enable_print_crowd_bid_info_to_asplog": "1",
                "DYNC_bes_shop_increase_ratio": "1",
                "DYNC_increase_ratios_into_simu_log": "1",
                "DYNC_increase_ratio_into_proxy": "1",
                "DYNC_bes_close_personal_mode": "1",
                "DYNC_add_adx_trans": "1",
                "DYNC_enable_adx_media_attribute": "1",
                "DYNC_enable_as_fill_apk_name": "1",
                "DYNC_enable_apk_name_pv_filter": "1",
                "DYNC_enable_bes_mvp_budget": "1",
                "DYNC_enable_winq_list":"1",
                "DYNC_component_mt": 1,
                "DYNC_add_bes_cache": 1,
                "DYNC_fix_qimao_cache": 1,
                "DYNC_enable_redis": 1,
                "DYNC_notice_add_tu_appsid_fix": 1,
                "DYNC_add_litesearch_redis_module": 1,
                "DYNC_enable_check_bes_request_feeddnnbesq_status": 1,
                "DYNC_enable_add_bes_orig_ctrq_to_asp_log": 1,
                "DYNC_enable_cache_with_bs_roiq":1,
                "DYNC_ctcvrq_value_from_bs":1,
                "DYNC_enable_bes_remaindeeproiq_framework":1,
                "DYNC_enable_bes_winq_request":1,
                "DYNC_enable_winq_info_asp":"1",
                "DYNC_enable_coef_winq_asp":"1",
                "DYNC_bes_winq_support_profit":"1",
                "DYNC_bes_winq_support_online_profit":"1",
                "DYNC_enable_init_ee_ratio":"1",
                "DYNC_enable_online_profit_adjust":"1",
                "DYNC_bes_adv_adcpm_ratio_switch":"1",
                "DYNC_enable_adcpm_flow_type":"1",
                "DYNC_enable_bes_tu_type_asp_log":"1",
                "DYNC_bes_third_adx_adcpm_ratio":"1",
                "DYNC_enable_winq_fc_support":"1",
                "DYNC_bes_winq_adcpm_bucket_adjust":"1",
                "DYNC_enable_winq_delta_limit":"1"
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models", "new_predict_phases[phase_name=unified_p" \
                "redict_phase].models[model_name=feedasq].enabled", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_clear_user_lbs_feature", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_get_crowdpackage_appinfo", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_cuid_visit_mode", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_record_visit_mode", "1")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
            "gid_conf[gid=43].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_q_info_from_cache].alive", 1)
        

        # imas_tester
        appinfo = "[{'score':'0.0','id':'fa21c9b05ac4aac953c2912e5c1f6a90'}," \
                    "{'score':'0.0','id':'64680f396de48bfc4e97367589838288'}]"
        crowd_package_ids = "['1134065','1167717']"
        increase_ratios = "['com.kuaishou.nebula:2.00000','com.smile.gifmaker:3.00000']"
        mt_group = "[{'mt':'16515','size_group':[{'width':'640','height':'320'}]}]"
        confdict_1 = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":3,
            "req_print":"cuid:A377367517B4C7570DE8A5B1EB191DD2;",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"mt_group\", \"value\":\"%s\"},"
                "{\"key\":\"fenrun_1288\", \"value_list\":["
                    "{\"key\": \"tu\", \"value\": \"1288_tu\"},"
                    "{\"key\": \"app_sid\", \"value\": \"1288_appsid\"}]},"
                "{\"key\":\"pic_width\",\"value\":\"1280\"},"
                "{\"key\":\"pic_height\", \"value\":\"720\"},"
                "{\"key\":\"video_vid\",\"value\":\"88888888\"},"
                "{\"key\":\"dislike_no_dsp\",\"value\":\"1\"},"
                "{\"key\":\"video_time_length\",\"value\":\"200\"},"
                "{\"key\":\"cmode\",\"value\":\"0\"},"
                "{\"key\":\"privacy_auth\",\"value\":\"2\"},"
                "{\"key\":\"crowdStatus\",\"value\":\"1\"},"
                "{\"key\":\"increase_ratios\",\"value\":\"%s\"},"
                "{\"key\":\"crowdPackageIds\",\"value\":\"%s\"},"
                "{\"key\":\"appInfo\",\"value\":\"%s\"}]}" % (mt_group, increase_ratios, crowd_package_ids, appinfo)
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict_1)

        bes_winq_xbox_data = [
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"100"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"200"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"300"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"4"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"5"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"6"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"7"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"8"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"9"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"10"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"11"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"12"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"13"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"14"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"15"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"16"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"17"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"18"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"19"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"20"
                }
            },
        ]


        for i in range(265):
            bes_winq_xbox_data = bes_winq_xbox_data + [ {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"100"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"200"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"300"
                }
            }]
            for m in range(1, 3):
                bes_winq_xbox_data = bes_winq_xbox_data + [ {
                        "status":"0",
                        "result_status":"0",
                        "result":{
                        "weight_lr_person":str(m + i * 2)
                        }
                } ]


        mapperdata1 = FeedAsXboxStubData()
        mapperdata1.setBesWinqAwareXbox_MapperData(len(bes_winq_xbox_data), bes_winq_xbox_data)
        self.t.xboxstub.setMapper(mapperdata1)

        results_winq = [{"instance_error_no": 0, "instance_results": \
            [{"q_error_no": 0, "q_name": "bes_winq", "q": 0.007777, "pv": 1, "is_pv_conf": False}]}]
        # set deeproiq general
        results_general = [{"instance_error_no": 0, "instance_results": \
            [{"q_error_no": 0, "q_name": "feedroiq_deep_general", "q": 0.008888, "pv": 1, "is_pv_conf": False}]}]

        self.t.new_predictor_stub.setFeedRoiqDeepGeneralData(results_general)
        self.t.new_predictor_stub.setBesWinqData(results_winq)


        ### 广告
        ###### 广告桩
        feedbsdata = FeedAsFeedProxyStubData()
        update = [\
            ### ocpc广告
            {"idea_id":111, "unit_id":111, "plan_id":111, "user_id":111, \
                    "match_type": 0, "mining_type": 22, \
                    "bid":4200, "bid_type":1, "q_value":100000, "ocpc_level":2, "ocpc_bid":10000, \
                    "trans_type":4, "ad_lib_src":4, "roi_q_value":8000, \
                    "general_trans_info":{"trans_id":1, "is_ocpc_deep":True, \
                    "deep_trans_type":27, "deep_ocpc_bid":40000}}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        
        ### 词表
        bes_winq_support_dict = BesWinqSupportDict()
        bes_winq_support_dict.append(**{"dim": 1, "adv_key":"111", "media_key": "1288_tu", 
            "boost_winq_info":"[\t1\t150000000\t1.1\t1.2\t10\t]"})
        bes_winq_support_dict.append(**{"dim": 4, "adv_key":"*", "media_key": "1288_tu", 
            "boost_winq_info":"[\t1\t150000000\t1.1\t1.2\t10\t]"})
        bes_winq_support_dict.append(**{"dim": 5, "adv_key":"*", "media_key": "1288_appsid", 
            "boost_winq_info":"[\t1\t150000000\t1.1\t1.2\t10\t]"})
        bes_winq_support_dict.append(**{"dim": 6, "adv_key":"*", "media_key": "700", 
            "boost_winq_info":"[\t1\t150000000\t1.1\t1.2\t10\t]"})
        self.t.feedas.setReloadFile(BesWinqSupportDict, bes_winq_support_dict)

        bes_adv_adcpm_ratio = BesAdvAdcpmRatio()
        bes_adv_adcpm_ratio.append(**{"app_sid":"1288_appsid",
            "tu":"*", "ad_cpm_ratio":0.6})
        self.t.feedas.setReloadFile(BesAdvAdcpmRatio, bes_adv_adcpm_ratio)


        bes_winq_support_profit_dict = BesWinqSupportProfitDict()
        bes_winq_support_profit_dict.append(**{"dim": 6, "media_key": "700", "user_id": 0, 
            "mining_type": -2, "boost_winq_profit_info":"[\t1\t500000000\t3\t0.9\t30000\t1.1\t1.1\t10\t]"})
        self.t.feedas.setReloadFile(BesWinqSupportProfitDict, bes_winq_support_profit_dict)

        bes_winq_online_profit_dict = BesWinqOnlineProfitDict()
        bes_winq_online_profit_dict.append(**{"dim": 6, "media_key": "700", "user_id": 0, 
            "mining_type": -2, "boost_online_profit_info":"[\t1\t500000000\t1.0\t3\t0.9\t1.2\t1.6\t1.5\t0.5\t]"})
        self.t.feedas.setReloadFile(BesWinqOnlineProfitDict, bes_winq_online_profit_dict)

        bes_winq_online_profit_adjust_dict = BesWinqOnlineProfitAdjustDict()
        bes_winq_online_profit_adjust_dict.append(**{"tu": "1288_tu", "sprice_ratio": 0.6, "up_adjust_ratio": 1.0, 
            "down_adjust_ratio": 1.0})
        self.t.feedas.setReloadFile(BesWinqOnlineProfitAdjustDict, bes_winq_online_profit_adjust_dict)

        bes_winq_support_userid_whitelist = BesWinqSupportUseridWhitelist()
        bes_winq_support_userid_whitelist.append(**{"userid": 111})
        self.t.feedas.setReloadFile(BesWinqSupportUseridWhitelist, bes_winq_support_userid_whitelist)

        bes_winq_adcpm_bucket_adjust_dict = BesWinqAdcpmBucketAdjustDict()
        bes_winq_adcpm_bucket_adjust_dict.append(**{"cmatch": "700", "tu": "*", 
            "boost_adcpm_profit_info":"[\t1\t500000000\t0.59\t1.00001\t]"})
        self.t.feedas.setReloadFile(BesWinqAdcpmBucketAdjustDict, bes_winq_adcpm_bucket_adjust_dict)
        

        #### ctrq
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":111, "ctrq":100000})
        idea_ctrq_dict.append(**{"idea_id":222, "ctrq":100000})
        idea_ctrq_dict.append(**{"idea_id":333, "ctrq":100000})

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

        exp_str = "[bes_winq_handler] adv[111] winq[7777]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


        ##### 测试bes_winq_extract插件
        exp_str = "[bes_winq_extract] adv[111] origin_winq[7777]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_extract] adv[111] ori_cpm is [15000000], coefficient is [1.100000], "\
                "tmp_ad_cpm is [16500002.000000], find bes_ecpm_bucket[267], ori_winq is [0.007777], "\
                "winq_aware_weight is [1.616211], new_winq is [0.037958]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "[bes_winq_extract] adv[111] ori_cpm is [15000000], coefficient is [2.100000], "\
                "tmp_ad_cpm is [31500002.000000], find bes_ecpm_bucket[268], ori_winq is [0.007777], "\
                "winq_aware_weight is [1.620117], new_winq is [0.038101]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_extract] winq_base set: adv[111] set winq_base[37958]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_extract] winq_list seek: adv[111] coefficient[1.00], winq_aware[37958]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_extract] winq_list seek: adv[111] coefficient[2.10], winq_aware[38101]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


        ##### 测试bes_winq_support插件
        exp_str = "[bes_winq_support] adv[111] seek BesWinqOnlineProfitDict, set tac_ratio[1.00], tag[3], "\
            "down_adcpm_ratio[0.90], increase_profit_ratio[1.20], up_adcpm_ratio[1.60], up_price_ratio[1.50], "\
            "decrease_profit_ratio[0.50]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_support] adv[111] seek BesWinqSupportUseridWhitelist, and set is_in_whitelist[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[calc_online_profit_adjust] calc_online_profit_adjust->adv[111], bid_type[1] ocpc_level[2] "\
            "ocpm_level[0] charge_mode[0], ad_cpm_ratio[1.0000], cur_winq[37958], used_price_ratio[1.0000], "\
            "used_adcpm_ratio[1.0000], tac_ratio[1.0000], sprice_ratio[0.5900], adjust_ratio[1.0000],"\
            "so get ori_adcpm[15000000], income[965033], outcome[569370], profit[395663]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[calc_online_profit_adjust] calc_online_profit_adjust->adv[111], bid_type[1] ocpc_level[2] "\
            "ocpm_level[0] charge_mode[0], ad_cpm_ratio[1.0000], cur_winq[38101], used_price_ratio[1.5000], "\
            "used_adcpm_ratio[1.0667], tac_ratio[1.0000], sprice_ratio[0.5900], adjust_ratio[1.0000],"\
            "so get ori_adcpm[15000000], income[1453004], outcome[914424], profit[538580]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_support] adv[111] profit[538580], decrease_profit_ratio[0.50], "\
            "so set max_coeffcient[1.60], max_winq[38101], winq_stra[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_support] ee_ratio[1.07], ee_fc_label[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_winq_support_survival_ori_adcpm(self):
        """
        test_winq_support_survival_ori_adcpm
        """
        ### 开关
        confdict = {\
                "DYNC_bes_compet_boost_abcs": "1",
                "DYNC_enable_bes_compet_vivo_log": "1",
                "DYNC_enable_print_crowd_bid_info_to_asplog": "1",
                "DYNC_bes_shop_increase_ratio": "1",
                "DYNC_increase_ratios_into_simu_log": "1",
                "DYNC_increase_ratio_into_proxy": "1",
                "DYNC_enable_feed_asq": "1",
                "DYNC_bes_close_personal_mode": "1",
                "DYNC_add_adx_trans": "1",
                "DYNC_enable_adx_media_attribute": "1",
                "DYNC_enable_as_fill_apk_name": "1",
                "DYNC_enable_apk_name_pv_filter": "1",
                "DYNC_enable_bes_mvp_budget": "1",
                "DYNC_enable_winq_list":"1",
                "DYNC_multiadvlist_strategy": 1,
                "DYNC_component_mt": 1,
                "DYNC_add_bes_cache": 1,
                "DYNC_fix_qimao_cache": 1,
                "DYNC_enable_redis": 1,
                "DYNC_notice_add_tu_appsid_fix": 1,
                "DYNC_add_litesearch_redis_module": 1,
                "DYNC_enable_check_bes_request_feeddnnbesq_status": 1,
                "DYNC_enable_add_bes_orig_ctrq_to_asp_log": 1,
                "DYNC_enable_cache_with_bs_roiq":1,
                "DYNC_ctcvrq_value_from_bs":1,
                "DYNC_enable_bes_remaindeeproiq_framework":1,
                "DYNC_enable_bes_winq_request":1,
                "DYNC_enable_winq_info_asp":"1",
                "DYNC_enable_coef_winq_asp":"1",
                "DYNC_enable_bes_winq_adx":"1",
                "DYNC_enable_bes_winq_param2":"1",
                "DYNC_enable_winq_use_continuous_feature":"1",
                "DYNC_enable_bes_winq_update_request": "1",
                "DYNC_bes_adv_adcpm_ratio_switch":"1",
                "DYNC_enable_bes_winq_for_survival": "1",
                "DYNC_enable_winq_to_adx": "1",
                "DYNC_enable_adcpm_flow_type":"1",
                "DYNC_enable_ori_ee_fc_adcpm":"1",
                "DYNC_bes_bidding_ee_v1":"1"
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("enable_feed_asq")
        self.t.feedas.ModifyConfByCfmod("new_predictor_models", "new_predict_phases[phase_name=unified_p" \
                "redict_phase].models[model_name=feedasq].enabled", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_clear_user_lbs_feature", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_get_crowdpackage_appinfo", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_cuid_visit_mode", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_record_visit_mode", "1")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
            "gid_conf[gid=43].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_q_info_from_cache].alive", 1)
        

        # imas_tester
        appinfo = "[{'score':'0.0','id':'fa21c9b05ac4aac953c2912e5c1f6a90'}," \
                    "{'score':'0.0','id':'64680f396de48bfc4e97367589838288'}]"
        crowd_package_ids = "['1134065','1167717']"
        increase_ratios = "['com.kuaishou.nebula:2.00000','com.smile.gifmaker:3.00000']"
        mt_group = "[{'mt':'16515','size_group':[{'width':'640','height':'320'}]}]"
        confdict_1 = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":3,
            "req_print":"cuid:A377367517B4C7570DE8A5B1EB191DD2;",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"mt_group\", \"value\":\"%s\"},"
                '{\"key\":\"ori_fc_ratio\", \"value\":\"0.90\"},'
                "{\"key\":\"fenrun_1288\", \"value_list\":["
                    "{\"key\": \"tu\", \"value\": \"1288_tu\"},"
                    "{\"key\": \"app_sid\", \"value\": \"1288_appsid\"}]},"
                "{\"key\":\"pic_width\",\"value\":\"1280\"},"
                "{\"key\":\"pic_height\", \"value\":\"720\"},"
                "{\"key\":\"video_vid\",\"value\":\"88888888\"},"
                "{\"key\":\"dislike_no_dsp\",\"value\":\"1\"},"
                "{\"key\":\"video_time_length\",\"value\":\"200\"},"
                "{\"key\":\"cmode\",\"value\":\"0\"},"
                "{\"key\":\"privacy_auth\",\"value\":\"2\"},"
                "{\"key\":\"crowdStatus\",\"value\":\"1\"},"
                "{\"key\":\"increase_ratios\",\"value\":\"%s\"},"
                "{\"key\":\"crowdPackageIds\",\"value\":\"%s\"},"
                "{\"key\":\"appInfo\",\"value\":\"%s\"}]}" % (mt_group, increase_ratios, crowd_package_ids, appinfo)
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict_1)

        bes_winq_xbox_data = [
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"100"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"200"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"300"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"4"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"5"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"6"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"7"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"8"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"9"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"10"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"11"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"12"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"13"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"14"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"15"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"16"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"17"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"18"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"19"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"20"
                }
            },
        ]


        for i in range(96):
            bes_winq_xbox_data = bes_winq_xbox_data + [ {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"100"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"200"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"300"
                }
            }]
            for m in range(1, 3):
                bes_winq_xbox_data = bes_winq_xbox_data + [ {
                        "status":"0",
                        "result_status":"0",
                        "result":{
                        "weight_lr_person":str(m + i * 2)
                        }
                } ]


        mapperdata1 = FeedAsXboxStubData()
        mapperdata1.setBesWinqAwareXbox_MapperData(len(bes_winq_xbox_data), bes_winq_xbox_data)
        self.t.xboxstub.setMapper(mapperdata1)

        results_winq = [{"instance_error_no": 0, "instance_results": \
            [{"q_error_no": 0, "q_name": "bes_winq_adx", "q": 0.007777, "pv": 1, "is_pv_conf": False,
                "reserved": '{"embedding":[0.1, 0.2, 0.99, 0.992]}'},
            {"q_error_no": 0, "q_name": "bes_winq_param2", "q": 0.00666, "pv": 1, "is_pv_conf": False}]}]
        # set deeproiq general
        results_general = [{"instance_error_no": 0, "instance_results": \
            [{"q_error_no": 0, "q_name": "feedroiq_deep_general", "q": 0.008888, "pv": 1, "is_pv_conf": False}]}]

        self.t.new_predictor_stub.setFeedRoiqDeepGeneralData(results_general)
        self.t.new_predictor_stub.setBesWinqAdxData(results_winq)


        ### 广告
        ###### 广告桩
        feedbsdata = FeedAsFeedProxyStubData()
        update = [\
            ### ocpc广告
            {"idea_id":111, "unit_id":111, "plan_id":111, "user_id":111, \
                    "match_type": 0, "mining_type": 22, \
                    "bid":4200, "bid_type":1, "q_value":100000, "ocpc_level":2, "ocpc_bid":10000, \
                    "trans_type":4, "ad_lib_src":4, "roi_q_value":8000, \
                    "general_trans_info":{"trans_id":1, "is_ocpc_deep":True, \
                    "deep_trans_type":27, "deep_ocpc_bid":40000}}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        
        ### 词表
        bes_winq_support_dict = BesWinqSupportDict()
        bes_winq_support_dict.append(**{"dim": 1, "adv_key":"111", "media_key": "1288_tu", 
            "boost_winq_info":"[\t1\t150000000\t1.1\t1.2\t10\t]"})
        bes_winq_support_dict.append(**{"dim": 4, "adv_key":"*", "media_key": "1288_tu", 
            "boost_winq_info":"[\t1\t150000000\t1.1\t1.2\t10\t]"})
        bes_winq_support_dict.append(**{"dim": 5, "adv_key":"*", "media_key": "1288_appsid", 
            "boost_winq_info":"[\t1\t150000000\t1.1\t1.2\t10\t]"})
        bes_winq_support_dict.append(**{"dim": 6, "adv_key":"*", "media_key": "700", 
            "boost_winq_info":"[\t1\t150000000\t1.1\t1.2\t10\t]"})
        self.t.feedas.setReloadFile(BesWinqSupportDict, bes_winq_support_dict)

        bes_adv_adcpm_ratio = BesAdvAdcpmRatio()
        bes_adv_adcpm_ratio.append(**{"app_sid":"1288_appsid",
            "tu":"*", "ad_cpm_ratio":0.6})
        self.t.feedas.setReloadFile(BesAdvAdcpmRatio, bes_adv_adcpm_ratio)
        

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
        
        exp_str = "[set_request_winq] cmatch [700] hit BesWinqRequestNewDict whitelist, brand [2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_handler] bes_winq survival_model_res:[4]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_handler] survival_model_res[0] value[0.100000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_handler] winq_survival_model_res[0] value[100000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_extract] winq_efc_label is [1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_extract] ori_ee_fc_adcpm is [13500000], ori_fc_ratio is [0.900000], ad_cpm is [15000000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_winq_extract] winq_list emplace_back: adv[111] coefficient[0.50], winq_aware[200000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "[bes_winq_extract] winq_list emplace_back: adv[111] coefficient[1.00], winq_aware[200000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_bes_pv_and_eshow_adjust(self):
        """
        show出价次数 & eshow 曝光状态的引入
        """
        ### 开关
        confdict = {\
                "DYNC_bes_compet_boost_abcs": "1",
                "DYNC_enable_bes_compet_vivo_log": "1",
                "DYNC_enable_print_crowd_bid_info_to_asplog": "1",
                "DYNC_bes_shop_increase_ratio": "1",
                "DYNC_increase_ratios_into_simu_log": "1",
                "DYNC_increase_ratio_into_proxy": "1",
                "DYNC_bes_close_personal_mode": "1",
                "DYNC_add_adx_trans": "1",
                "DYNC_enable_adx_media_attribute": "1",
                "DYNC_enable_as_fill_apk_name": "1",
                "DYNC_enable_apk_name_pv_filter": "1",
                "DYNC_enable_bes_mvp_budget": "1",
                "DYNC_enable_winq_list":"1",
                "DYNC_component_mt": 1,
                "DYNC_add_bes_cache": 1,
                "DYNC_fix_qimao_cache": 1,
                "DYNC_enable_redis": 1,
                "DYNC_notice_add_tu_appsid_fix": 1,
                "DYNC_add_litesearch_redis_module": 1,
                "DYNC_enable_check_bes_request_feeddnnbesq_status": 1,
                "DYNC_enable_add_bes_orig_ctrq_to_asp_log": 1,
                "DYNC_enable_cache_with_bs_roiq":1,
                "DYNC_ctcvrq_value_from_bs":1,
                "DYNC_enable_bes_remaindeeproiq_framework":1,
                "DYNC_enable_bes_winq_request":1,
                "DYNC_enable_winq_info_asp":"1",
                "DYNC_enable_coef_winq_asp":"1",
                "DYNC_bes_winq_support_profit":"1",
                # "DYNC_bes_winq_support_lever":"1",
                "DYNC_bes_winq_support_online_profit":"1",  
                "DYNC_enable_init_ee_ratio":"1",
                "DYNC_bes_pv_and_eshow_adjust":1,
                "DYNC_parse_crowd_tags":1,
                "DYNC_eshow_freq_control_xbox": "1",
                "DYNC_enable_eshow_media_groupid": "1",
                "DYNC_add_user_xbox_center": "1"
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models", "new_predict_phases[phase_name=unified_p" \
                "redict_phase].models[model_name=feedasq].enabled", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_clear_user_lbs_feature", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_get_crowdpackage_appinfo", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_cuid_visit_mode", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_record_visit_mode", "1")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
            "gid_conf[gid=43].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_q_info_from_cache].alive", 1)
        

        # imas_tester
        appinfo = "[{'score':'0.0','id':'fa21c9b05ac4aac953c2912e5c1f6a90'}," \
                    "{'score':'0.0','id':'64680f396de48bfc4e97367589838288'}]"
        crowd_package_ids = "['1134065','1167717']"
        increase_ratios = "['com.kuaishou.nebula:2.00000','com.smile.gifmaker:3.00000']"
        mt_group = "[{'mt':'16515','size_group':[{'width':'640','height':'320'}]}]"
        confdict_1 = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":3,
            "req_print":"cuid:A377367517B4C7570DE8A5B1EB191DD2;",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"mt_group\", \"value\":\"%s\"},"
                "{\"key\":\"device_id\", \"value\":\"866111038940704\"},"
                "{\"key\":\"crowd_tags\",\"value\":\"4#58|6#3|10#1\"},"
                "{\"key\":\"fenrun_1288\", \"value_list\":["
                    "{\"key\": \"tu\", \"value\": \"1288_tu\"},"
                    "{\"key\": \"app_sid\", \"value\": \"1288_appsid\"}]},"
                "{\"key\":\"pic_width\",\"value\":\"1280\"},"
                "{\"key\":\"pic_height\", \"value\":\"720\"},"
                "{\"key\":\"video_vid\",\"value\":\"88888888\"},"
                "{\"key\":\"dislike_no_dsp\",\"value\":\"1\"},"
                "{\"key\":\"video_time_length\",\"value\":\"200\"},"
                "{\"key\":\"cmode\",\"value\":\"0\"},"
                "{\"key\":\"privacy_auth\",\"value\":\"2\"},"
                "{\"key\":\"crowdStatus\",\"value\":\"1\"},"
                "{\"key\":\"increase_ratios\",\"value\":\"%s\"},"
                "{\"key\":\"crowdPackageIds\",\"value\":\"%s\"},"
                "{\"key\":\"appInfo\",\"value\":\"%s\"}]}" % (mt_group, increase_ratios, crowd_package_ids, appinfo)
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict_1)

        bes_winq_xbox_data = [
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"100"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"200"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"300"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"4"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"5"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"6"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"7"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"8"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"9"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"10"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"11"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"12"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"13"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"14"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"15"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"16"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"17"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"18"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"19"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"20"
                }
            },
        ]


        for i in range(265):
            bes_winq_xbox_data = bes_winq_xbox_data + [ {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"100"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"200"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"300"
                }
            }]
            for m in range(1, 3):
                bes_winq_xbox_data = bes_winq_xbox_data + [ {
                        "status":"0",
                        "result_status":"0",
                        "result":{
                        "weight_lr_person":str(m + i * 2)
                        }
                } ]


        mapperdata1 = FeedAsXboxStubData()
        mapperdata1.setBesWinqAwareXbox_MapperData(len(bes_winq_xbox_data), bes_winq_xbox_data)
        self.t.xboxstub.setMapper(mapperdata1)

        self.mapperdata = FeedAsXboxStubData()
        self.xboxInfo = []
        xboxData = {"status":"0", "result_status":"0", "result": {"eshow_freq_cnt": 4}}
        self.xboxInfo.append(xboxData)
        self.mapperdata.setEshowFreqControlCrowds_MapperData(len(self.xboxInfo), self.xboxInfo)
        self.t.xboxstub.setMapper(self.mapperdata)

        results_winq = [{"instance_error_no": 0, "instance_results": \
            [{"q_error_no": 0, "q_name": "bes_winq", "q": 0.007777, "pv": 1, "is_pv_conf": False}]}]
        # set deeproiq general
        results_general = [{"instance_error_no": 0, "instance_results": \
            [{"q_error_no": 0, "q_name": "feedroiq_deep_general", "q": 0.008888, "pv": 1, "is_pv_conf": False}]}]

        self.t.new_predictor_stub.setFeedRoiqDeepGeneralData(results_general)
        self.t.new_predictor_stub.setBesWinqData(results_winq)


        ### 广告
        ###### 广告桩
        feedbsdata = FeedAsFeedProxyStubData()
        update = [\
            ### ocpc广告
            {"idea_id":111, "unit_id":111, "plan_id":111, "user_id":111, \
                    "match_type": 0, "mining_type": 22, \
                    "bid":4200, "bid_type":1, "q_value":100000, "ocpc_level":2, "ocpc_bid":10000, \
                    "trans_type":4, "ad_lib_src":4, "roi_q_value":8000, \
                    "general_trans_info":{"trans_id":1, "is_ocpc_deep":True, \
                    "deep_trans_type":27, "deep_ocpc_bid":40000}}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        
        ### 词表
        bes_winq_support_dict = BesWinqSupportDict()
        bes_winq_support_dict.append(**{"dim": 1, "adv_key":"111", "media_key": "1288_tu", 
            "boost_winq_info":"[\t1\t150000000\t1.1\t1.2\t10\t]"})
        bes_winq_support_dict.append(**{"dim": 4, "adv_key":"*", "media_key": "1288_tu", 
            "boost_winq_info":"[\t1\t150000000\t1.1\t1.2\t10\t]"})
        bes_winq_support_dict.append(**{"dim": 5, "adv_key":"*", "media_key": "1288_appsid", 
            "boost_winq_info":"[\t1\t150000000\t1.1\t1.2\t10\t]"})
        bes_winq_support_dict.append(**{"dim": 6, "adv_key":"*", "media_key": "700", 
            "boost_winq_info":"[\t1\t150000000\t1.1\t1.2\t10\t]"})
        self.t.feedas.setReloadFile(BesWinqSupportDict, bes_winq_support_dict)


        bes_winq_support_profit_dict = BesWinqSupportProfitDict()
        bes_winq_support_profit_dict.append(**{"dim": 6, "media_key": "700", "user_id": 0, 
            "mining_type": -2, "boost_winq_profit_info":"[\t1\t500000000\t3\t0.9\t10\t1.6\t1.5\t10\t]"})
        self.t.feedas.setReloadFile(BesWinqSupportProfitDict, bes_winq_support_profit_dict)

        bes_winq_online_profit_dict = BesWinqOnlineProfitDict()
        bes_winq_online_profit_dict.append(**{"dim": 6, "media_key": "700", "user_id": 0, 
            "mining_type": -2, "boost_online_profit_info":"[\t1\t500000000\t0.6\t3\t0.9\t1.02\t1.1\t1.1\t0.98\t]"})
        self.t.feedas.setReloadFile(BesWinqOnlineProfitDict, bes_winq_online_profit_dict)
        
        bes_pv_and_eshow_adjust_dict = BesPvAndEshowAdjustDict()
        bes_pv_and_eshow_adjust_dict.append(**{"cmatch": "700", "bes_tu_type": 0, "app_sid": "1288_appsid", 
            "tu": "1288_tu", "adv_eshow_limit": 5, "adv_pv_cnt_limit": "[\t6\t]",
            "pv_and_eshow_adjust": "[\t1.1\t]"})
        self.t.feedas.setReloadFile(BesPvAndEshowAdjustDict, bes_pv_and_eshow_adjust_dict)

        ### media_groupid词表
        eshow_media_groupid_dict = EshowMediaGroupidDict()
        eshow_media_groupid_dict.append(**{"cmatch": 700, "app_sid": "1288_appsid", \
                "tu": "1288_tu", "media_groupid": "chapin"})
        self.t.feedas.setReloadFile(EshowMediaGroupidDict, eshow_media_groupid_dict)

        ### 曝光频控前置xbox词表
        eshow_freq_control_dict = EshowFreqControlDict()
        eshow_freq_control_dict.append(**{"deviceid_media_groupid": "866111038940704_chapin", \
                "eshow_freq_cnt": 4})
        self.t.feedas.setReloadFile(EshowFreqControlDict, eshow_freq_control_dict)

        #### ctrq
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":111, "ctrq":100000})
        idea_ctrq_dict.append(**{"idea_id":222, "ctrq":100000})
        idea_ctrq_dict.append(**{"idea_id":333, "ctrq":100000})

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

        ###测试bes_pv_and_eshow_adjust 开关

        exp_str = "tu[1288_tu], set single_device_pv[3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "cmatch[700] bes_tu_type[0] app_sid[1288_appsid] tu[1288_tu] seek BesPvAndEshowAdjustDict, " \
            "set adv_eshow_limit[5], adv_pv_cnt_limit[6], winq_shows_up_adjust_ratio[1.10]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "single_device_pv[3] less than adv_pv_cnt_limit[6], set winq_shows_up_adjust_ratio[1.10]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[111] winq_stra_profit[15000000_30#_1.00_1.00_116640_69984_46656_" \
            "1.00_0.90_116640_62985_53655#1_0.90_7776#0.90#4_0_3_1.10]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_bes_pv_and_eshow_adjust1(self):
        """
        show出价次数 & eshow 曝光状态的引入
        """
        ### 开关
        confdict = {\
                "DYNC_bes_compet_boost_abcs": "1",
                "DYNC_enable_bes_compet_vivo_log": "1",
                "DYNC_enable_print_crowd_bid_info_to_asplog": "1",
                "DYNC_bes_shop_increase_ratio": "1",
                "DYNC_increase_ratios_into_simu_log": "1",
                "DYNC_increase_ratio_into_proxy": "1",
                "DYNC_bes_close_personal_mode": "1",
                "DYNC_add_adx_trans": "1",
                "DYNC_enable_adx_media_attribute": "1",
                "DYNC_enable_as_fill_apk_name": "1",
                "DYNC_enable_apk_name_pv_filter": "1",
                "DYNC_enable_bes_mvp_budget": "1",
                "DYNC_enable_winq_list":"1",
                "DYNC_component_mt": 1,
                "DYNC_add_bes_cache": 1,
                "DYNC_fix_qimao_cache": 1,
                "DYNC_enable_redis": 1,
                "DYNC_notice_add_tu_appsid_fix": 1,
                "DYNC_add_litesearch_redis_module": 1,
                "DYNC_enable_check_bes_request_feeddnnbesq_status": 1,
                "DYNC_enable_add_bes_orig_ctrq_to_asp_log": 1,
                "DYNC_enable_cache_with_bs_roiq":1,
                "DYNC_ctcvrq_value_from_bs":1,
                "DYNC_enable_bes_remaindeeproiq_framework":1,
                "DYNC_enable_bes_winq_request":1,
                "DYNC_enable_winq_info_asp":"1",
                "DYNC_enable_coef_winq_asp":"1",
                "DYNC_bes_winq_support_profit":"1",
                # "DYNC_bes_winq_support_lever":"1",
                "DYNC_bes_winq_support_online_profit":"1",  
                "DYNC_enable_init_ee_ratio":"1",
                "DYNC_bes_pv_and_eshow_adjust":1,
                "DYNC_parse_crowd_tags":1,
                "DYNC_eshow_freq_control_xbox": "1",
                "DYNC_enable_eshow_media_groupid": "1",
                "DYNC_add_user_xbox_center": "1"
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models", "new_predict_phases[phase_name=unified_p" \
                "redict_phase].models[model_name=feedasq].enabled", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_clear_user_lbs_feature", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_get_crowdpackage_appinfo", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_cuid_visit_mode", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_record_visit_mode", "1")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
            "gid_conf[gid=43].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_q_info_from_cache].alive", 1)
        

        # imas_tester
        appinfo = "[{'score':'0.0','id':'fa21c9b05ac4aac953c2912e5c1f6a90'}," \
                    "{'score':'0.0','id':'64680f396de48bfc4e97367589838288'}]"
        crowd_package_ids = "['1134065','1167717']"
        increase_ratios = "['com.kuaishou.nebula:2.00000','com.smile.gifmaker:3.00000']"
        mt_group = "[{'mt':'16515','size_group':[{'width':'640','height':'320'}]}]"
        confdict_1 = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":3,
            "req_print":"cuid:A377367517B4C7570DE8A5B1EB191DD2;",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"mt_group\", \"value\":\"%s\"},"
                "{\"key\":\"device_id\", \"value\":\"866111038940704\"},"
                "{\"key\":\"crowd_tags\",\"value\":\"4#58|6#3|10#1\"},"
                "{\"key\":\"fenrun_1288\", \"value_list\":["
                    "{\"key\": \"tu\", \"value\": \"1288_tu\"},"
                    "{\"key\": \"app_sid\", \"value\": \"1288_appsid\"}]},"
                "{\"key\":\"pic_width\",\"value\":\"1280\"},"
                "{\"key\":\"pic_height\", \"value\":\"720\"},"
                "{\"key\":\"video_vid\",\"value\":\"88888888\"},"
                "{\"key\":\"dislike_no_dsp\",\"value\":\"1\"},"
                "{\"key\":\"video_time_length\",\"value\":\"200\"},"
                "{\"key\":\"cmode\",\"value\":\"0\"},"
                "{\"key\":\"privacy_auth\",\"value\":\"2\"},"
                "{\"key\":\"crowdStatus\",\"value\":\"1\"},"
                "{\"key\":\"increase_ratios\",\"value\":\"%s\"},"
                "{\"key\":\"crowdPackageIds\",\"value\":\"%s\"},"
                "{\"key\":\"appInfo\",\"value\":\"%s\"}]}" % (mt_group, increase_ratios, crowd_package_ids, appinfo)
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict_1)

        bes_winq_xbox_data = [
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"100"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"200"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"300"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"4"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"5"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"6"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"7"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"8"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"9"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"10"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"11"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"12"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"13"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"14"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"15"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"16"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"17"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"18"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"19"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"20"
                }
            },
        ]


        for i in range(265):
            bes_winq_xbox_data = bes_winq_xbox_data + [ {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"100"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"200"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"300"
                }
            }]
            for m in range(1, 3):
                bes_winq_xbox_data = bes_winq_xbox_data + [ {
                        "status":"0",
                        "result_status":"0",
                        "result":{
                        "weight_lr_person":str(m + i * 2)
                        }
                } ]


        mapperdata1 = FeedAsXboxStubData()
        mapperdata1.setBesWinqAwareXbox_MapperData(len(bes_winq_xbox_data), bes_winq_xbox_data)
        self.t.xboxstub.setMapper(mapperdata1)

        self.mapperdata = FeedAsXboxStubData()
        self.xboxInfo = []
        xboxData = {"status":"0", "result_status":"0", "result": {"eshow_freq_cnt": 10}}
        self.xboxInfo.append(xboxData)
        self.mapperdata.setEshowFreqControlCrowds_MapperData(len(self.xboxInfo), self.xboxInfo)
        self.t.xboxstub.setMapper(self.mapperdata)

        results_winq = [{"instance_error_no": 0, "instance_results": \
            [{"q_error_no": 0, "q_name": "bes_winq", "q": 0.007777, "pv": 1, "is_pv_conf": False}]}]
        # set deeproiq general
        results_general = [{"instance_error_no": 0, "instance_results": \
            [{"q_error_no": 0, "q_name": "feedroiq_deep_general", "q": 0.008888, "pv": 1, "is_pv_conf": False}]}]

        self.t.new_predictor_stub.setFeedRoiqDeepGeneralData(results_general)
        self.t.new_predictor_stub.setBesWinqData(results_winq)


        ### 广告
        ###### 广告桩
        feedbsdata = FeedAsFeedProxyStubData()
        update = [\
            ### ocpc广告
            {"idea_id":111, "unit_id":111, "plan_id":111, "user_id":111, \
                    "match_type": 0, "mining_type": 22, \
                    "bid":4200, "bid_type":1, "q_value":100000, "ocpc_level":2, "ocpc_bid":10000, \
                    "trans_type":4, "ad_lib_src":4, "roi_q_value":8000, \
                    "general_trans_info":{"trans_id":1, "is_ocpc_deep":True, \
                    "deep_trans_type":27, "deep_ocpc_bid":40000}}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        
        ### 词表
        bes_winq_support_dict = BesWinqSupportDict()
        bes_winq_support_dict.append(**{"dim": 1, "adv_key":"111", "media_key": "1288_tu", 
            "boost_winq_info":"[\t1\t150000000\t1.1\t1.2\t10\t]"})
        bes_winq_support_dict.append(**{"dim": 4, "adv_key":"*", "media_key": "1288_tu", 
            "boost_winq_info":"[\t1\t150000000\t1.1\t1.2\t10\t]"})
        bes_winq_support_dict.append(**{"dim": 5, "adv_key":"*", "media_key": "1288_appsid", 
            "boost_winq_info":"[\t1\t150000000\t1.1\t1.2\t10\t]"})
        bes_winq_support_dict.append(**{"dim": 6, "adv_key":"*", "media_key": "700", 
            "boost_winq_info":"[\t1\t150000000\t1.1\t1.2\t10\t]"})
        self.t.feedas.setReloadFile(BesWinqSupportDict, bes_winq_support_dict)


        bes_winq_support_profit_dict = BesWinqSupportProfitDict()
        bes_winq_support_profit_dict.append(**{"dim": 6, "media_key": "700", "user_id": 0, 
            "mining_type": -2, "boost_winq_profit_info":"[\t1\t500000000\t3\t0.9\t10\t1.6\t1.5\t10\t]"})
        self.t.feedas.setReloadFile(BesWinqSupportProfitDict, bes_winq_support_profit_dict)

        bes_winq_online_profit_dict = BesWinqOnlineProfitDict()
        bes_winq_online_profit_dict.append(**{"dim": 6, "media_key": "700", "user_id": 0, 
            "mining_type": -2, "boost_online_profit_info":"[\t1\t500000000\t0.6\t3\t0.9\t1.02\t1.1\t1.1\t0.98\t]"})
        self.t.feedas.setReloadFile(BesWinqOnlineProfitDict, bes_winq_online_profit_dict)
        
        bes_pv_and_eshow_adjust_dict = BesPvAndEshowAdjustDict()
        bes_pv_and_eshow_adjust_dict.append(**{"cmatch": "700", "bes_tu_type": 0, "app_sid": "1288_appsid", 
            "tu": "1288_tu", "adv_eshow_limit": 5, "adv_pv_cnt_limit": "[\t6\t]", 
            "pv_and_eshow_adjust": "[\t1.1\t]"})
        self.t.feedas.setReloadFile(BesPvAndEshowAdjustDict, bes_pv_and_eshow_adjust_dict)

        ### media_groupid词表
        eshow_media_groupid_dict = EshowMediaGroupidDict()
        eshow_media_groupid_dict.append(**{"cmatch": 700, "app_sid": "1288_appsid", \
                "tu": "1288_tu", "media_groupid": "chapin"})
        self.t.feedas.setReloadFile(EshowMediaGroupidDict, eshow_media_groupid_dict)

        ### 曝光频控前置xbox词表
        eshow_freq_control_dict = EshowFreqControlDict()
        eshow_freq_control_dict.append(**{"deviceid_media_groupid": "866111038940704_chapin", \
                "eshow_freq_cnt": 10})
        self.t.feedas.setReloadFile(EshowFreqControlDict, eshow_freq_control_dict)

        #### ctrq
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":111, "ctrq":100000})
        idea_ctrq_dict.append(**{"idea_id":222, "ctrq":100000})
        idea_ctrq_dict.append(**{"idea_id":333, "ctrq":100000})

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

        ###测试bes_pv_and_eshow_adjust 开关

        exp_str = "tu[1288_tu], set single_device_pv[3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "cmatch[700] bes_tu_type[0] app_sid[1288_appsid] tu[1288_tu] seek BesPvAndEshowAdjustDict, " \
        "set adv_eshow_limit[5], adv_pv_cnt_limit[6], winq_shows_up_adjust_ratio[1.10]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "eshow_freq_cnt[10] greater than adv_eshow_limit[5], set winq_eshow_status[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[111] winq_stra_profit[15000000_30#_1.00_1.00_116640_69984_46656_" \
            "1.00_0.90_116640_62985_53655#1_0.90_7776#0.90#10_1_3_1.00]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_bes_pv_and_eshow_adjust2(self):
        """
        show出价次数 & eshow 曝光状态的引入
        """
        ### 开关
        confdict = {\
                "DYNC_bes_compet_boost_abcs": "1",
                "DYNC_enable_bes_compet_vivo_log": "1",
                "DYNC_enable_print_crowd_bid_info_to_asplog": "1",
                "DYNC_bes_shop_increase_ratio": "1",
                "DYNC_increase_ratios_into_simu_log": "1",
                "DYNC_increase_ratio_into_proxy": "1",
                "DYNC_bes_close_personal_mode": "1",
                "DYNC_add_adx_trans": "1",
                "DYNC_enable_adx_media_attribute": "1",
                "DYNC_enable_as_fill_apk_name": "1",
                "DYNC_enable_apk_name_pv_filter": "1",
                "DYNC_enable_bes_mvp_budget": "1",
                "DYNC_enable_winq_list":"1",
                "DYNC_component_mt": 1,
                "DYNC_add_bes_cache": 1,
                "DYNC_fix_qimao_cache": 1,
                "DYNC_enable_redis": 1,
                "DYNC_notice_add_tu_appsid_fix": 1,
                "DYNC_add_litesearch_redis_module": 1,
                "DYNC_enable_check_bes_request_feeddnnbesq_status": 1,
                "DYNC_enable_add_bes_orig_ctrq_to_asp_log": 1,
                "DYNC_enable_cache_with_bs_roiq":1,
                "DYNC_ctcvrq_value_from_bs":1,
                "DYNC_enable_bes_remaindeeproiq_framework":1,
                "DYNC_enable_bes_winq_request":1,
                "DYNC_enable_winq_info_asp":"1",
                "DYNC_enable_coef_winq_asp":"1",
                "DYNC_bes_winq_support_profit":"1",
                # "DYNC_bes_winq_support_lever":"1",
                "DYNC_bes_winq_support_online_profit":"1",  
                "DYNC_enable_init_ee_ratio":"1",
                "DYNC_bes_pv_and_eshow_adjust":1,
                "DYNC_parse_crowd_tags":1,
                "DYNC_eshow_freq_control_xbox": "1",
                "DYNC_enable_eshow_media_groupid": "1",
                "DYNC_add_user_xbox_center": "1"
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models", "new_predict_phases[phase_name=unified_p" \
                "redict_phase].models[model_name=feedasq].enabled", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_clear_user_lbs_feature", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_get_crowdpackage_appinfo", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_cuid_visit_mode", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_record_visit_mode", "1")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
            "gid_conf[gid=43].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_q_info_from_cache].alive", 1)
        

        # imas_tester
        appinfo = "[{'score':'0.0','id':'fa21c9b05ac4aac953c2912e5c1f6a90'}," \
                    "{'score':'0.0','id':'64680f396de48bfc4e97367589838288'}]"
        crowd_package_ids = "['1134065','1167717']"
        increase_ratios = "['com.kuaishou.nebula:2.00000','com.smile.gifmaker:3.00000']"
        mt_group = "[{'mt':'16515','size_group':[{'width':'640','height':'320'}]}]"
        confdict_1 = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":3,
            "req_print":"cuid:A377367517B4C7570DE8A5B1EB191DD2;",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"mt_group\", \"value\":\"%s\"},"
                "{\"key\":\"device_id\", \"value\":\"866111038940704\"},"
                "{\"key\":\"crowd_tags\",\"value\":\"4#58|6#10|10#1\"},"
                "{\"key\":\"fenrun_1288\", \"value_list\":["
                    "{\"key\": \"tu\", \"value\": \"1288_tu\"},"
                    "{\"key\": \"app_sid\", \"value\": \"1288_appsid\"}]},"
                "{\"key\":\"pic_width\",\"value\":\"1280\"},"
                "{\"key\":\"pic_height\", \"value\":\"720\"},"
                "{\"key\":\"video_vid\",\"value\":\"88888888\"},"
                "{\"key\":\"dislike_no_dsp\",\"value\":\"1\"},"
                "{\"key\":\"video_time_length\",\"value\":\"200\"},"
                "{\"key\":\"cmode\",\"value\":\"0\"},"
                "{\"key\":\"privacy_auth\",\"value\":\"2\"},"
                "{\"key\":\"crowdStatus\",\"value\":\"1\"},"
                "{\"key\":\"increase_ratios\",\"value\":\"%s\"},"
                "{\"key\":\"crowdPackageIds\",\"value\":\"%s\"},"
                "{\"key\":\"appInfo\",\"value\":\"%s\"}]}" % (mt_group, increase_ratios, crowd_package_ids, appinfo)
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict_1)

        bes_winq_xbox_data = [
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"100"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"200"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"300"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"4"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"5"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"6"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"7"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"8"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"9"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"10"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"11"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"12"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"13"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"14"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"15"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"16"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"17"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"18"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"19"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"20"
                }
            },
        ]


        for i in range(265):
            bes_winq_xbox_data = bes_winq_xbox_data + [ {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"100"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"200"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"300"
                }
            }]
            for m in range(1, 3):
                bes_winq_xbox_data = bes_winq_xbox_data + [ {
                        "status":"0",
                        "result_status":"0",
                        "result":{
                        "weight_lr_person":str(m + i * 2)
                        }
                } ]


        mapperdata1 = FeedAsXboxStubData()
        mapperdata1.setBesWinqAwareXbox_MapperData(len(bes_winq_xbox_data), bes_winq_xbox_data)
        self.t.xboxstub.setMapper(mapperdata1)

        self.mapperdata = FeedAsXboxStubData()
        self.xboxInfo = []
        xboxData = {"status":"0", "result_status":"0", "result": {"eshow_freq_cnt": 10}}
        self.xboxInfo.append(xboxData)
        self.mapperdata.setEshowFreqControlCrowds_MapperData(len(self.xboxInfo), self.xboxInfo)
        self.t.xboxstub.setMapper(self.mapperdata)

        results_winq = [{"instance_error_no": 0, "instance_results": \
            [{"q_error_no": 0, "q_name": "bes_winq", "q": 0.007777, "pv": 1, "is_pv_conf": False}]}]
        # set deeproiq general
        results_general = [{"instance_error_no": 0, "instance_results": \
            [{"q_error_no": 0, "q_name": "feedroiq_deep_general", "q": 0.008888, "pv": 1, "is_pv_conf": False}]}]

        self.t.new_predictor_stub.setFeedRoiqDeepGeneralData(results_general)
        self.t.new_predictor_stub.setBesWinqData(results_winq)


        ### 广告
        ###### 广告桩
        feedbsdata = FeedAsFeedProxyStubData()
        update = [\
            ### ocpc广告
            {"idea_id":111, "unit_id":111, "plan_id":111, "user_id":111, \
                    "match_type": 0, "mining_type": 22, \
                    "bid":4200, "bid_type":1, "q_value":100000, "ocpc_level":2, "ocpc_bid":10000, \
                    "trans_type":4, "ad_lib_src":4, "roi_q_value":8000, \
                    "general_trans_info":{"trans_id":1, "is_ocpc_deep":True, \
                    "deep_trans_type":27, "deep_ocpc_bid":40000}}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        
        ### 词表
        bes_winq_support_dict = BesWinqSupportDict()
        bes_winq_support_dict.append(**{"dim": 1, "adv_key":"111", "media_key": "1288_tu", 
            "boost_winq_info":"[\t1\t150000000\t1.1\t1.2\t10\t]"})
        bes_winq_support_dict.append(**{"dim": 4, "adv_key":"*", "media_key": "1288_tu", 
            "boost_winq_info":"[\t1\t150000000\t1.1\t1.2\t10\t]"})
        bes_winq_support_dict.append(**{"dim": 5, "adv_key":"*", "media_key": "1288_appsid", 
            "boost_winq_info":"[\t1\t150000000\t1.1\t1.2\t10\t]"})
        bes_winq_support_dict.append(**{"dim": 6, "adv_key":"*", "media_key": "700", 
            "boost_winq_info":"[\t1\t150000000\t1.1\t1.2\t10\t]"})
        self.t.feedas.setReloadFile(BesWinqSupportDict, bes_winq_support_dict)


        bes_winq_support_profit_dict = BesWinqSupportProfitDict()
        bes_winq_support_profit_dict.append(**{"dim": 6, "media_key": "700", "user_id": 0, 
            "mining_type": -2, "boost_winq_profit_info":"[\t1\t500000000\t3\t0.9\t10\t1.6\t1.5\t10\t]"})
        self.t.feedas.setReloadFile(BesWinqSupportProfitDict, bes_winq_support_profit_dict)

        bes_winq_online_profit_dict = BesWinqOnlineProfitDict()
        bes_winq_online_profit_dict.append(**{"dim": 6, "media_key": "700", "user_id": 0, 
            "mining_type": -2, "boost_online_profit_info":"[\t1\t500000000\t0.6\t3\t0.9\t1.02\t1.1\t1.1\t0.98\t]"})
        self.t.feedas.setReloadFile(BesWinqOnlineProfitDict, bes_winq_online_profit_dict)
        
        bes_pv_and_eshow_adjust_dict = BesPvAndEshowAdjustDict()
        bes_pv_and_eshow_adjust_dict.append(**{"cmatch": "700", "bes_tu_type": 0, "app_sid": "1288_appsid", 
            "tu": "1288_tu", "adv_eshow_limit": 20, "adv_pv_cnt_limit": "[\t6\t]", 
            "pv_and_eshow_adjust": "[\t1.1\t]"})
        self.t.feedas.setReloadFile(BesPvAndEshowAdjustDict, bes_pv_and_eshow_adjust_dict)

        ### media_groupid词表
        eshow_media_groupid_dict = EshowMediaGroupidDict()
        eshow_media_groupid_dict.append(**{"cmatch": 700, "app_sid": "1288_appsid", \
                "tu": "1288_tu", "media_groupid": "chapin"})
        self.t.feedas.setReloadFile(EshowMediaGroupidDict, eshow_media_groupid_dict)

        ### 曝光频控前置xbox词表
        eshow_freq_control_dict = EshowFreqControlDict()
        eshow_freq_control_dict.append(**{"deviceid_media_groupid": "866111038940704_chapin", \
                "eshow_freq_cnt": 10})
        self.t.feedas.setReloadFile(EshowFreqControlDict, eshow_freq_control_dict)

        #### ctrq
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":111, "ctrq":100000})
        idea_ctrq_dict.append(**{"idea_id":222, "ctrq":100000})
        idea_ctrq_dict.append(**{"idea_id":333, "ctrq":100000})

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

        ###测试bes_pv_and_eshow_adjust 开关

        exp_str = "tu[1288_tu], set single_device_pv[10]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "cmatch[700] bes_tu_type[0] app_sid[1288_appsid] tu[1288_tu] seek BesPvAndEshowAdjustDict, " \
            "set adv_eshow_limit[20], adv_pv_cnt_limit[6], winq_shows_up_adjust_ratio[1.00]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[111] winq_stra_profit[15000000_30#_1.00_1.00_116640_69984_46656_" \
            "1.00_0.90_116640_62985_53655#1_0.90_7776#0.90#10_0_10_1.00]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_bes_pv_and_eshow_adjust3(self):
        """
        show出价次数 & eshow 曝光状态的引入
        """
        ### 开关
        confdict = {\
                "DYNC_bes_compet_boost_abcs": "1",
                "DYNC_enable_bes_compet_vivo_log": "1",
                "DYNC_enable_print_crowd_bid_info_to_asplog": "1",
                "DYNC_bes_shop_increase_ratio": "1",
                "DYNC_increase_ratios_into_simu_log": "1",
                "DYNC_increase_ratio_into_proxy": "1",
                "DYNC_bes_close_personal_mode": "1",
                "DYNC_add_adx_trans": "1",
                "DYNC_enable_adx_media_attribute": "1",
                "DYNC_enable_as_fill_apk_name": "1",
                "DYNC_enable_apk_name_pv_filter": "1",
                "DYNC_enable_bes_mvp_budget": "1",
                "DYNC_enable_winq_list":"1",
                "DYNC_component_mt": 1,
                "DYNC_add_bes_cache": 1,
                "DYNC_fix_qimao_cache": 1,
                "DYNC_enable_redis": 1,
                "DYNC_notice_add_tu_appsid_fix": 1,
                "DYNC_add_litesearch_redis_module": 1,
                "DYNC_enable_check_bes_request_feeddnnbesq_status": 1,
                "DYNC_enable_add_bes_orig_ctrq_to_asp_log": 1,
                "DYNC_enable_cache_with_bs_roiq":1,
                "DYNC_ctcvrq_value_from_bs":1,
                "DYNC_enable_bes_remaindeeproiq_framework":1,
                "DYNC_enable_bes_winq_request":1,
                "DYNC_enable_winq_info_asp":"1",
                "DYNC_enable_coef_winq_asp":"1",
                "DYNC_bes_winq_support_profit":"1",
                # "DYNC_bes_winq_support_lever":"1",
                "DYNC_bes_winq_support_online_profit":"1",  
                "DYNC_enable_init_ee_ratio":"1",
                "DYNC_bes_pv_and_eshow_adjust":1,
                "DYNC_parse_crowd_tags":1,
                "DYNC_eshow_freq_control_xbox": "1",
                "DYNC_enable_eshow_media_groupid": "1",
                "DYNC_add_user_xbox_center": "1"
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models", "new_predict_phases[phase_name=unified_p" \
                "redict_phase].models[model_name=feedasq].enabled", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_clear_user_lbs_feature", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_get_crowdpackage_appinfo", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_cuid_visit_mode", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_record_visit_mode", "1")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
            "gid_conf[gid=43].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_q_info_from_cache].alive", 1)
        

        # imas_tester
        appinfo = "[{'score':'0.0','id':'fa21c9b05ac4aac953c2912e5c1f6a90'}," \
                    "{'score':'0.0','id':'64680f396de48bfc4e97367589838288'}]"
        crowd_package_ids = "['1134065','1167717']"
        increase_ratios = "['com.kuaishou.nebula:2.00000','com.smile.gifmaker:3.00000']"
        mt_group = "[{'mt':'16515','size_group':[{'width':'640','height':'320'}]}]"
        confdict_1 = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":3,
            "req_print":"cuid:A377367517B4C7570DE8A5B1EB191DD2;",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"mt_group\", \"value\":\"%s\"},"
                "{\"key\":\"device_id\", \"value\":\"866111038940704\"},"
                "{\"key\":\"crowd_tags\",\"value\":\"4#58|6#-1|10#1\"},"
                "{\"key\":\"fenrun_1288\", \"value_list\":["
                    "{\"key\": \"tu\", \"value\": \"1288_tu\"},"
                    "{\"key\": \"app_sid\", \"value\": \"1288_appsid\"}]},"
                "{\"key\":\"pic_width\",\"value\":\"1280\"},"
                "{\"key\":\"pic_height\", \"value\":\"720\"},"
                "{\"key\":\"video_vid\",\"value\":\"88888888\"},"
                "{\"key\":\"dislike_no_dsp\",\"value\":\"1\"},"
                "{\"key\":\"video_time_length\",\"value\":\"200\"},"
                "{\"key\":\"cmode\",\"value\":\"0\"},"
                "{\"key\":\"privacy_auth\",\"value\":\"2\"},"
                "{\"key\":\"crowdStatus\",\"value\":\"1\"},"
                "{\"key\":\"increase_ratios\",\"value\":\"%s\"},"
                "{\"key\":\"crowdPackageIds\",\"value\":\"%s\"},"
                "{\"key\":\"appInfo\",\"value\":\"%s\"}]}" % (mt_group, increase_ratios, crowd_package_ids, appinfo)
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict_1)

        bes_winq_xbox_data = [
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"100"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"200"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"300"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"4"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"5"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"6"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"7"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"8"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"9"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"10"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"11"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"12"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"13"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"14"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"15"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"16"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"17"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"18"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"19"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"20"
                }
            },
        ]


        for i in range(265):
            bes_winq_xbox_data = bes_winq_xbox_data + [ {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"100"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"200"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"300"
                }
            }]
            for m in range(1, 3):
                bes_winq_xbox_data = bes_winq_xbox_data + [ {
                        "status":"0",
                        "result_status":"0",
                        "result":{
                        "weight_lr_person":str(m + i * 2)
                        }
                } ]


        mapperdata1 = FeedAsXboxStubData()
        mapperdata1.setBesWinqAwareXbox_MapperData(len(bes_winq_xbox_data), bes_winq_xbox_data)
        self.t.xboxstub.setMapper(mapperdata1)

        self.mapperdata = FeedAsXboxStubData()
        self.xboxInfo = []
        xboxData = {"status":"0", "result_status":"0", "result": {"eshow_freq_cnt": 10}}
        self.xboxInfo.append(xboxData)
        self.mapperdata.setEshowFreqControlCrowds_MapperData(len(self.xboxInfo), self.xboxInfo)
        self.t.xboxstub.setMapper(self.mapperdata)

        results_winq = [{"instance_error_no": 0, "instance_results": \
            [{"q_error_no": 0, "q_name": "bes_winq", "q": 0.007777, "pv": 1, "is_pv_conf": False}]}]
        # set deeproiq general
        results_general = [{"instance_error_no": 0, "instance_results": \
            [{"q_error_no": 0, "q_name": "feedroiq_deep_general", "q": 0.008888, "pv": 1, "is_pv_conf": False}]}]

        self.t.new_predictor_stub.setFeedRoiqDeepGeneralData(results_general)
        self.t.new_predictor_stub.setBesWinqData(results_winq)


        ### 广告
        ###### 广告桩
        feedbsdata = FeedAsFeedProxyStubData()
        update = [\
            ### ocpc广告
            {"idea_id":111, "unit_id":111, "plan_id":111, "user_id":111, \
                    "match_type": 0, "mining_type": 22, \
                    "bid":4200, "bid_type":1, "q_value":100000, "ocpc_level":2, "ocpc_bid":10000, \
                    "trans_type":4, "ad_lib_src":4, "roi_q_value":8000, \
                    "general_trans_info":{"trans_id":1, "is_ocpc_deep":True, \
                    "deep_trans_type":27, "deep_ocpc_bid":40000}}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        
        ### 词表
        bes_winq_support_dict = BesWinqSupportDict()
        bes_winq_support_dict.append(**{"dim": 1, "adv_key":"111", "media_key": "1288_tu", 
            "boost_winq_info":"[\t1\t150000000\t1.1\t1.2\t10\t]"})
        bes_winq_support_dict.append(**{"dim": 4, "adv_key":"*", "media_key": "1288_tu", 
            "boost_winq_info":"[\t1\t150000000\t1.1\t1.2\t10\t]"})
        bes_winq_support_dict.append(**{"dim": 5, "adv_key":"*", "media_key": "1288_appsid", 
            "boost_winq_info":"[\t1\t150000000\t1.1\t1.2\t10\t]"})
        bes_winq_support_dict.append(**{"dim": 6, "adv_key":"*", "media_key": "700", 
            "boost_winq_info":"[\t1\t150000000\t1.1\t1.2\t10\t]"})
        self.t.feedas.setReloadFile(BesWinqSupportDict, bes_winq_support_dict)


        bes_winq_support_profit_dict = BesWinqSupportProfitDict()
        bes_winq_support_profit_dict.append(**{"dim": 6, "media_key": "700", "user_id": 0, 
            "mining_type": -2, "boost_winq_profit_info":"[\t1\t500000000\t3\t0.9\t10\t1.6\t1.5\t10\t]"})
        self.t.feedas.setReloadFile(BesWinqSupportProfitDict, bes_winq_support_profit_dict)

        bes_winq_online_profit_dict = BesWinqOnlineProfitDict()
        bes_winq_online_profit_dict.append(**{"dim": 6, "media_key": "700", "user_id": 0, 
            "mining_type": -2, "boost_online_profit_info":"[\t1\t500000000\t0.6\t3\t0.9\t1.02\t1.1\t1.1\t0.98\t]"})
        self.t.feedas.setReloadFile(BesWinqOnlineProfitDict, bes_winq_online_profit_dict)
        
        bes_pv_and_eshow_adjust_dict = BesPvAndEshowAdjustDict()
        bes_pv_and_eshow_adjust_dict.append(**{"cmatch": "700", "bes_tu_type": 0, "app_sid": "1288_appsid", 
            "tu": "1288_tu", "adv_eshow_limit": 20, "adv_pv_cnt_limit": "[\t6\t]", 
            "pv_and_eshow_adjust": "[\t1.1\t]"})
        self.t.feedas.setReloadFile(BesPvAndEshowAdjustDict, bes_pv_and_eshow_adjust_dict)

        ### media_groupid词表
        eshow_media_groupid_dict = EshowMediaGroupidDict()
        eshow_media_groupid_dict.append(**{"cmatch": 700, "app_sid": "1288_appsid", \
                "tu": "1288_tu", "media_groupid": "chapin"})
        self.t.feedas.setReloadFile(EshowMediaGroupidDict, eshow_media_groupid_dict)

        ### 曝光频控前置xbox词表
        eshow_freq_control_dict = EshowFreqControlDict()
        eshow_freq_control_dict.append(**{"deviceid_media_groupid": "866111038940704_chapin", \
                "eshow_freq_cnt": 10})
        self.t.feedas.setReloadFile(EshowFreqControlDict, eshow_freq_control_dict)

        #### ctrq
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":111, "ctrq":100000})
        idea_ctrq_dict.append(**{"idea_id":222, "ctrq":100000})
        idea_ctrq_dict.append(**{"idea_id":333, "ctrq":100000})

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

        ###测试bes_pv_and_eshow_adjust 开关

        exp_str = "tu[1288_tu], set single_device_pv[-1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "cmatch[700] bes_tu_type[0] app_sid[1288_appsid] tu[1288_tu] seek BesPvAndEshowAdjustDict, " \
            "set adv_eshow_limit[20], adv_pv_cnt_limit[6], winq_shows_up_adjust_ratio[1.10]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[111] winq_stra_profit[15000000_30#_1.00_1.00_116640_69984_46656_" \
            "1.00_0.90_116640_62985_53655#1_0.90_7776#0.90#10_0_-1_1.00]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
