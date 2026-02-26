#!/usr/bin/env python
# -*- coding: utf-8 -*-
"""
@author: yuyang37
@copyright: Baidu Inc
@date: 2024
"""
from lib.feedasmodule.feedas_import import *

class TestMediaAccelerateColdBoostNew(FeedAsCase):
    """
    TestMediaAccelerateColdBoostNew
    """
    OWNER = "yuyang37"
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
                "DYNC_enable_bes_adcpm_divid_barrel": "1",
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
                "DYNC_enable_bes_adcpm_divid_v3": "1",
                "DYNC_bes_media_accelerate_coldboost":"1",
                "DYNC_bes_media_accelerate_coldboost_bucket":"1",
                "DYNC_add_bes_boost_log":"1",
                "DYNC_get_enetity_id_from_proxy":"1",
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
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]." \
                "plugin_desc[plugin_name=bes_tu_user_adcpmdividbarrel].alive", 1)

    def test_media_accelerate_cold_boost_bucket_plugin_new(self):
        """
        test_media_accelerate_cold_boost_bucket_plugin_new
        """
        redisdata = FeedAsRedisStubData(self.mp.m.env_num)
        self.day_of_year = time.strftime("%Y-%m-%d", time.localtime())
        pv_key = "866111038940704" + "_" + str(self.day_of_year)
        print(pv_key)
        redisdata.setIncrData(pv_key)
        confdict = {
                "DYNC_bes_change_gfp": "1",
                "DYNC_move_plugin_to_data_prepare_parallel": "1",
                "DYNC_enable_bes_tu_type_asp_log": "1",
                "DYNC_enable_bes_tu_type_asp_log": "1",
                "DYNC_enable_bid_trace": "1",
                "DYNC_enable_adcpm_ratio_traced": "1",
                }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]." \
                "plugin_desc[plugin_name=bes_media_accelerate_coldboost_plugin].alive", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare]."\
                "plugin_desc[plugin_name=set_status_before_predictor].alive", 1)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=smart_bid]."\
                "plugin_desc[plugin_name=bes_ocpc_shallow_bid].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=smart_bid]." \
                "plugin_desc[plugin_name=bes_media_accelerate_coldboost_plugin_new].alive", 1)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=smart_bid]." \
                "plugin_desc[plugin_name=bes_boost_bid_support].alive", 1)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=calc_score]." \
                "plugin_desc[plugin_name=bes_calc_multarget_score].alive", 1)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]." \
                "plugin_desc[plugin_name=calc_gsp_bes].alive", 0)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]." \
                "plugin_desc[plugin_name=calc_gfp_bes].alive", 1)

        #pd mincpm
        bes_tu_to_min_cpm_dict = BesTuToMinCpmDict()
        bes_tu_to_min_cpm_dict.append(**{"tu":"1288_tu", "min_cpm":"8785"})
        self.t.feedas.setReloadFile(BesTuToMinCpmDict, bes_tu_to_min_cpm_dict)

        ### gfp一价配置词表
        bes_generalized_first_price_dict = BesGeneralizedFirstPriceDict()
        bes_generalized_first_price_dict.append(**{"cmatch": 700, "app_sid": "1288_appsid", \
                "tu":"1288_tu", "cpx_price_ratio": 0.9})
        self.t.feedas.setReloadFile(BesGeneralizedFirstPriceDict, bes_generalized_first_price_dict)

        bes_media_accelerate_flow_control_dict = BesMediaAccelerateFlowControlDict()
        bes_media_accelerate_flow_control_dict.append(**{"cmatch":700, "app_sid":"1288_appsid",
            "tu": "1288_tu", "flow_control_ratio":1.0, "flow_control_bucket_ratio":1.0})
        self.t.feedas.setReloadFile(BesMediaAccelerateFlowControlDict, bes_media_accelerate_flow_control_dict)

        bes_media_accelerate_cold_boost_dict = BesMediaAccelerateColdboostDict()
        bes_media_accelerate_cold_boost_dict.append(**{"cmatch":700, "app_sid":"1288_appsid",
            "tu": "1288_tu", "trans_type":0, "mining_type":-1, "entity_id_new":0,
            "user_id":1381761, "target_cpm":300000, "upper_limit":100.0})
        self.t.feedas.setReloadFile(BesMediaAccelerateColdboostDict, bes_media_accelerate_cold_boost_dict)

        bes_media_accelerate_cold_boost_bucket_dict = BesMediaAccelerateColdboostBucketDict()
        bes_media_accelerate_cold_boost_bucket_dict.append(**{"cmatch":700, "app_sid":"1288_appsid",
            "tu": "1288_tu", "trans_type":0, "mining_type":-1, "entity_id_new":0,
            "user_id":1381761, "upper_limit":100.0, "bucket_type":1,
            "bucket_target_cpm":"[\t1\t3000000\t300000\t]"})
        self.t.feedas.setReloadFile(BesMediaAccelerateColdboostBucketDict,
            bes_media_accelerate_cold_boost_bucket_dict)

        feedbsdata = FeedAsFeedProxyStubData()
        update = [\
        {"idea_id":114, "bid":2, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":1381761, "plan_id": 1141, "unit_id": 1142, "entity_id": 1381761,
                "winfo_id": 1143, "match_type": 14, "mining_type": 116,
                "ocpc_level":2, "ocpc_bid":1800, "roi_q_value":100000,
                "general_trans_info":{}, "mining_type_trigger_list":[116, 109, 0, 38]},
        {"idea_id":115, "bid":2, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":1381762, "plan_id": 1151, "unit_id": 1152, "entity_id": 1381762,
                "winfo_id": 1153, "match_type": 14, "mining_type": 116,
                "ocpc_level":2, "ocpc_bid":1900, "roi_q_value":100000,
                "general_trans_info":{}, "mining_type_trigger_list":[116, 192, 0, 38]}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        #### ctrq
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":114, "ctrq":100000})
        idea_ctrq_dict.append(**{"idea_id":115, "ctrq":100000})

        #### roiq
        results = [\
                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.02, "pv": 1, "is_pv_conf": False}]},
                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.02, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setFeedBesRoiqData(results)

        #dnnbesq
        results = [\
                {"instance_error_no": 0, "instance_results": [
                {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.244, "pv": 1, "is_pv_conf": False}]},
                {"instance_error_no": 0, "instance_results": [
                {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.244, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setFeeddnnbesqData(results)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_strs = [
            "besas: cmatch[700] appsid[1288_appsid] tu[1288_tu] find flow_control_ratio[1.00]" \
            " flow_control_bucket_ratio[1.00]",
            "besas: accelerate_asn[3], req_num[6] as_truncate_num[3]",

            "besas: hit bucket dict and flow_control_bucket_ratio part",
            "besas: cmatch[700] appsid[1288_appsid] tu[1288_tu] trans_type[1] mining_type[116] " \
            "entity_id_new[1381761] user_id[1381761] find adcpm_bucket_dict " \
            "bucket_left[1] bucket_right[3000000] target_cpm[300000] upper_limit[100.00] bucket_type[1] " \
            "adv->accelerate_type[2]",

            "besas: set target_cpm[300000000] > min_cpm[8785000], need accelerate",
            "besas: accelerate_flag[1] accelerate_i[1]",

            "besas: ad_extra_info_pb set boost_id[adx_2] accelerate_type"
        ]
        for exp_str in exp_strs:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))    
