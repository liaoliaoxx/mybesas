#!/usr/bin/env python
# -*- coding: utf-8 -*-
"""
@author: zhaotao03
@copyright: Baidu Inc
@date: 2023
"""
from lib.feedasmodule.feedas_import import *

class TestBesCompetVivoBoost(FeedAsCase):
    """
    TestBesCompetVivoBoost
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


    def test_1(self):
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
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models", "new_predict_phases[phase_name=unified_p" \
                "redict_phase].models[model_name=feedasq].enabled", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_clear_user_lbs_feature", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_get_crowdpackage_appinfo", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_cuid_visit_mode", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_record_visit_mode", "1")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name="
                + "interact_with_predictor].alive", "1")

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                 "gid_conf[gid=43].stra_desc[name=price]." \
                "plugin_desc[plugin_name=bes_compet_vivo_boost].alive", 1)

        ### 词表
        bes_compet_vivo_dict = BesCompetVivoDict()
        bes_compet_vivo_dict.append(**{"cmatch": 700, "app_sid":'1288_appsid', "tu":"1288_tu", "cust_id":1111,
            "mining_type":-2, "high_level":-2, "bes_compet_vivo_bucket":"[\t1\t1000000000\t-2\t5.0\t3.0\t1.4\t]"})
        bes_compet_vivo_dict.append(**{"cmatch": 700, "app_sid":'1288_appsid', "tu":"1288_tu", "cust_id":2222,
            "mining_type":-2, "high_level":-2, "bes_compet_vivo_bucket":"[\t1\t1000000000\t-2\t5.0\t2.0\t2.0\t]"})
        bes_compet_vivo_dict.append(**{"cmatch": 700, "app_sid":'1288_appsid', "tu":"1288_tu", "cust_id":3333,
            "mining_type":-2, "high_level":-2, "bes_compet_vivo_bucket":"[\t1\t1000000000\t-2\t5.0\t1.5\t1.5\t]"})
        self.t.feedas.setReloadFile(BesCompetVivoDict, bes_compet_vivo_dict)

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

        ### 广告
        ###### 广告桩
        feedbsdata = FeedAsFeedProxyStubData()
        update = [\
            ### ocpc广告
            {"idea_id":111, "bid":2, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":1111, "plan_id": 111, "unit_id": 111,
                "winfo_id": 111, "match_type": 14, "mining_type": 11,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000, "apk_name":"com.kuaishou.nebula",
                "general_trans_info":{}, "mining_type_trigger_list":[116, 109, 192, 0, 38]},
            ### ocpc广告
            {"idea_id":211, "bid":2, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":2222, "plan_id": 211, "unit_id": 211,
                "winfo_id": 211, "match_type": 14, "mining_type":22,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000, "apk_name":"com.smile.gifmaker",
                "general_trans_info":{}, "mining_type_trigger_list":[116, 109, 192, 0, 38]},
            ### ocpc广告
            {"idea_id":311, "bid":2, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":3333, "plan_id": 311, "unit_id": 311,
                "winfo_id": 311, "match_type": 15, "mining_type":44,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000, "apk_name":"com.smile.gifmaker",
                "general_trans_info":{}, "mining_type_trigger_list":[116, 109, 192, 0, 38]}]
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
        exp_str = "hit bes_compet_vivo_dict: cmatch[700], app_sid[1288_appsid], user_id[1111], " \
                "price[60], adcpm_ratio[1.00], adcpm_vivo_info[com.kuaishou.nebula_2.00_3000000_1_1000000000" \
                "_60_1.00_2.00_3.00_1.40_2.00_1.00]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


        #### 广告2222
        exp_str = "hit bes_compet_vivo_dict: cmatch[700], app_sid[1288_appsid], user_id[2222], " \
                "price[60], adcpm_ratio[1.50], adcpm_vivo_info[com.smile.gifmaker_3.00_3000000_1_1000000000" \
                "_60_1.50_3.00_2.00_2.00_2.00_1.50]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        #### 广告3333
        exp_str = "hit bes_compet_vivo_dict: cmatch[700], app_sid[1288_appsid], user_id[3333], " \
                "price[45], adcpm_ratio[1.50], adcpm_vivo_info[com.smile.gifmaker_3.00_3000000_1_1000000000" \
                "_45_1.50_3.00_1.50_1.50_1.50_1.50]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_huawei_sug_dict(self):
        """
        test_huawei_sug_dict
        """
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
                "DYNC_bes_close_personal_mode": "1",
                "DYNC_add_adx_trans":"1",
                "DYNC_parse_crowd_package_ids_v2":"1",
                "DYNC_enable_adx_media_attribute":"1",
                "DYNC_enable_user_understand_signal_xbox":"1",
                "DYNC_add_adplus_trans_info":"1",
                "DYNC_enable_apk_channel":"1",
                "DYNC_bes_quick_app_media_into_model_asp":"1",
                "DYNC_bes_huawei_sug_bid_price":"1",
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models", "new_predict_phases[phase_name=unified_p" \
                "redict_phase].models[model_name=feedasq].enabled", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_clear_user_lbs_feature", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_get_crowdpackage_appinfo", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_cuid_visit_mode", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_record_visit_mode", "1")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name="
                + "interact_with_predictor].alive", "1")

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                 "gid_conf[gid=43].stra_desc[name=price]." \
                "plugin_desc[plugin_name=bes_compet_vivo_boost].alive", 1)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                 "gid_conf[gid=43].stra_desc[name=price]." \
                "plugin_desc[plugin_name=bes_huawei_sug_boost].alive", 1)

        bes_huawei_sug_dict = BesHuaweiSugDict()
        bes_huawei_sug_dict.append(**{"cmatch": 700, "app_sid":'1288_appsid', "tu":"1288_tu", "cust_id":1111,
            "mining_type":-2, "bes_huawei_sug_bucket":"[\t1\t1000000000\t-2\t5.0\t3.0\t1.4\t]"})
        bes_huawei_sug_dict.append(**{"cmatch": 700, "app_sid":'1288_appsid', "tu":"1288_tu", "cust_id":2222,
            "mining_type":-2, "bes_huawei_sug_bucket":"[\t1\t1000000000\t-2\t5.0\t2.0\t2.0\t]"})
        bes_huawei_sug_dict.append(**{"cmatch": 700, "app_sid":'1288_appsid', "tu":"1288_tu", "cust_id":3333,
            "mining_type":-2, "bes_huawei_sug_bucket":"[\t1\t1000000000\t-2\t5.0\t1.5\t1.5\t]"})
        self.t.feedas.setReloadFile(BesHuaweiSugDict, bes_huawei_sug_dict)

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
                "{\"key\":\"sug_bid_price\",\"value\":\"350000\"},"
                "{\"key\":\"increase_ratios\",\"value\":\"%s\"},"
                "{\"key\":\"crowdPackageIds\",\"value\":\"%s\"},"
                "{\"key\":\"appInfo\",\"value\":\"%s\"}]}" % (mt_group, increase_ratios, crowd_package_ids, appinfo)
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict_1)

        feedbsdata = FeedAsFeedProxyStubData()
        update = [\
            {"idea_id":111, "bid":2, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":1111, "plan_id": 111, "unit_id": 111,
                "winfo_id": 111, "match_type": 14, "mining_type": 11,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000, "apk_name":"com.kuaishou.nebula",
                "general_trans_info":{}, "mining_type_trigger_list":[116, 109, 192, 0, 38]},
            {"idea_id":211, "bid":2, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":2222, "plan_id": 211, "unit_id": 211,
                "winfo_id": 211, "match_type": 14, "mining_type":22,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000, "apk_name":"com.smile.gifmaker",
                "general_trans_info":{}, "mining_type_trigger_list":[116, 109, 192, 0, 38]},
            {"idea_id":311, "bid":2, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":3333, "plan_id": 311, "unit_id": 311,
                "winfo_id": 311, "match_type": 15, "mining_type":44,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000, "apk_name":"com.smile.gifmaker",
                "general_trans_info":{}, "mining_type_trigger_list":[116, 109, 192, 0, 38]}]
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

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "hit bes_huawei_sug_dict: cmatch[700], app_sid[1288_appsid], user_id[1111]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "hit bes_huawei_sug_dict: cmatch[700], app_sid[1288_appsid], user_id[2222]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "hit bes_huawei_sug_dict: cmatch[700], app_sid[1288_appsid], user_id[3333]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def test_bes_ov_compet(self):
        """
        test_bes_ov_compet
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
                "DYNC_enable_bid_trace": "1",
                "DYNC_enable_apk_name_pv_filter": "1",
                "DYNC_enable_bes_mvp_budget": "1",
                "DYNC_enable_bid_trace": "1",
                "DYNC_enable_adcpm_ratio_traced": "1",
                "DYNC_enable_adcpm_flow_type":"1",
                "DYNC_bes_third_adx_adcpm_ratio":"1",
                "DYNC_bes_mvp_top1_move":"1",
                "DYNC_mvp_add_boost_type_k_field":"1",
                "DYNC_bes_mvp_top_support_simu_log":"1",
                "DYNC_bes_ocpc_to_ocpm_v1":"1",
                "DYNC_bes_ocpc_to_ocpm_v2":"1",
                "DYNC_fix_freq_control_new":"1",
                "DYNC_ocpc_into_k_log":"1",
                "DYNC_enable_mt_comp_level_into_afdbes":"1",
                "DYNC_add_mt_comp_level_kfield":"1",
                "DYNC_mt_comp_level_simu_log":"1",
                "DYNC_add_mt_comp_level_asp_log":"1",
                "DYNC_bes_mt_comp_level_new":"1",
                "DYNC_enable_bes_deeproiq_model":"1",
                "DYNC_enable_mt_comp_blacklist_new":"1",
                "DYNC_add_mt_comp_revert_level":"1",
                "DYNC_bes_compet_boost": "1",
                "DYNC_bes_compet_boost_v2": "1",
                "DYNC_bes_compet_boost_abcs": "1",
                "DYNC_bes_compet_boost_biaoji": "1",
                "DYNC_bes_compet_boost_shuaci":"1",
                "DYNC_bes_adv_adcpm_ratio_switch":"1",
                "DYNC_bes_bidding_ee_v1":"1",
                "DYNC_bes_bidding_ee_v2":"1",
                "DYNC_enable_bes_deviceid_pv_group": "1",
                "DYNC_enable_redis_cluster": "1",
                "DYNC_enable_unified_division": "1",
                "DYNC_rec_reason_us_freq_data": "1",
                "DYNC_enable_call_to_action_tag_asp": "1",
                "DYNC_move_plugin_to_data_prepare_parallel": "1",
                "DYNC_bes_add_boost_log": "1",
                "DYNC_enable_eshow_freq_control": "1",
                "DYNC_eshow_freq_control_fc_support_exit": "1",
                "DYNC_enable_bid_trace": "1",
                "DYNC_enable_ocpc_bid_ratio": "1",
                "DYNC_enable_bes_bid_exit": "1",
                "DYNC_buy_sell_interact_with_redis": 1,
                "DYNC_buy_sell_bid_trunc_v1": 1,
                
                "DYNC_eshow_freq_control_label": "1",
                "DYNC_enable_parse_competition_info": "1",
                "DYNC_ums_srcids": "1",
                "DYNC_bes_third_adx_adcpm_ratio":"1",
                "DYNC_add_user_xbox_center": "1",
                "DYNC_add_bes_related_field": "1",
                "DYNC_bes_compet_boost_v3": "1",
                "DYNC_eshow_freq_control_xbox": "1",
                "DYNC_enable_eshow_media_groupid": "1",
                "DYNC_add_media_groupid_strategy_thr": "1",
                "DYNC_enable_ee_ratio_media_groupid": "1",
                "DYNC_mt_comp_eshow_thr_exit": "1",
                "DYNC_eshow_freq_control_label_new": "1",
                "DYNC_eshow_freq_control_skip_buy_sell": "1",
                "DYNC_enable_adcpm_flow_type":"1",
                "DYNC_adjust_adcpm_ratio_beforehead": "1",
                "DYNC_bes_antou_adjust_beforehead": "1",
                "DYNC_enable_adcpm_ratio_traced": "1",
                "DYNC_fix_media_groupid_thr": "1",
                "DYNC_fix_price_bid_trace_log": "1",
                }
        self.t.feedas.setGflag("enable_redis_cluster", "yes")
        self.t.feedas.setGflag("enable_feed_user_xbox_center", "yes")
        self.t.feedas.setGflag("enable_feeduserq")
        self.t.feedas.setGflag("use_user_embedding")
        self.t.feedas.ModifyConfByCfmod("global_params", "redis_cluster_process_expect_run_time", 2)
        self.t.feedas.InsertConfByCfmod("modules", "[phase[4].@module]")
        self.t.feedas.InsertConfByCfmod("modules", "phase[4].module[-1].identifier", "RedisClusterProcessModule")

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_trade_id", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_use_meg_user_trade_new", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_call_to_meg_trade2_asp", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_ocpc_deep_obid_pk", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_ocpc_deep_trans_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_deeproiq_model", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_ocpc_deep_ad_bid_coef_new", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_deeptrans_update_dict", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_deep_coef_add_tu_level", "1")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeptrans_update_dict_srcids", "1092,1251,1288")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_deep_transtypes", "25,26,28")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_bes_levels", "0,1,2,3,4,5,6")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbes_roiq_srcids", "1092,1251,1288")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_srcids", "1092,1251,1288")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_bes_level_list", "0,1,2,3,4,5,6")
        self.t.feedas.ModifyConfByCfmod("global_params", "eshow_freq_control_crowds_table_name", \
                "eshow-freq-control-crowds")
        self.t.feedas.ModifyConfByCfmod("global_params", "eshow_freq_control_crowds_xbox_srcids", "1251,1288,1301,1408")

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]." \
                "plugin_desc[plugin_name=bes_extra_support].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]."\
                "plugin_desc[plugin_name=set_tu_userid_q_bucket].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_adcpm_ratio_exit].alive", 1)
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

        self.mapperdata = FeedAsXboxStubData()
        self.xboxInfo = []
        xboxData = {"status":"0", "result_status":"0", "result": {"eshow_freq_cnt": 4}}
        self.xboxInfo.append(xboxData)
        self.mapperdata.setEshowFreqControlCrowds_MapperData(len(self.xboxInfo), self.xboxInfo)
        self.t.xboxstub.setMapper(self.mapperdata)
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models", "new_predict_phases[phase_name=unified_p" \
                "redict_phase].models[model_name=feedasq].enabled", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_clear_user_lbs_feature", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_get_crowdpackage_appinfo", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_cuid_visit_mode", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_record_visit_mode", "1")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare]."\
                "plugin_desc[plugin_name=set_status_new].plugin_params.minbid", 10)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare].plugin_desc[plugin_name="
                + "interact_with_predictor].alive", "0")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=smart_bid]."\
                "plugin_desc[plugin_name=bes_ocpc_shallow_bid].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare]."\
                "plugin_desc[plugin_name=set_trace_adcpm_ratio].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare].plugin_desc[plugin_name="
                + "interact_with_predictor].alive", "0")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare]."\
                "plugin_desc[plugin_name=set_status_before_predictor].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=smart_bid]." \
                "plugin_desc[plugin_name=bes_ov_compet_boost].alive", 1)

        ### 词表
        bes_ov_compet_dict = BesOVCompetDict()
        bes_ov_compet_dict.append(**{"cmatch": 700, "app_sid":'1288_appsid', "tu":"1288_tu", "cust_id":1111,
            "mining_type":-2, "high_level":-2, "bes_ov_compet_bucket":"[\t1\t1000000000\t-2\t5.0\t3.0\t1.4\t]"})
        bes_ov_compet_dict.append(**{"cmatch": 700, "app_sid":'1288_appsid', "tu":"1288_tu", "cust_id":2222,
            "mining_type":-2, "high_level":-2, "bes_ov_compet_bucket":"[\t1\t1000000000\t-2\t5.0\t2.0\t2.0\t]"})
        bes_ov_compet_dict.append(**{"cmatch": 700, "app_sid":'1288_appsid', "tu":"1288_tu", "cust_id":3333,
            "mining_type":-2, "high_level":-2, "bes_ov_compet_bucket":"[\t1\t1000000000\t-2\t5.0\t1.5\t1.5\t]"})
        self.t.feedas.setReloadFile(BesOVCompetDict, bes_ov_compet_dict)

        bes_third_adx_adcpm_ratio = BesThirdAdxAdcpmRatio()
        bes_third_adx_adcpm_ratio.append(**{"app_sid":"1288_appsid",
        "tu":"1288_tu", "ad_cpm_ratio":0.66})
        self.t.feedas.setReloadFile(BesThirdAdxAdcpmRatio, bes_third_adx_adcpm_ratio)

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

        ### 广告
        ###### 广告桩
        feedbsdata = FeedAsFeedProxyStubData()
        update = [\
            ### ocpc广告
            {"idea_id":111, "bid":2, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":1111, "plan_id": 111, "unit_id": 111,
                "winfo_id": 111, "match_type": 14, "mining_type": 11,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000, "apk_name":"com.kuaishou.nebula",
                "general_trans_info":{}, "mining_type_trigger_list":[116, 109, 192, 0, 38]},
            ### ocpc广告
            {"idea_id":211, "bid":2, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":2222, "plan_id": 211, "unit_id": 211,
                "winfo_id": 211, "match_type": 14, "mining_type":22,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000, "apk_name":"com.smile.gifmaker",
                "general_trans_info":{}, "mining_type_trigger_list":[116, 109, 192, 0, 38]},
            ### ocpc广告
            {"idea_id":311, "bid":2, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":3333, "plan_id": 311, "unit_id": 311,
                "winfo_id": 311, "match_type": 15, "mining_type":44,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000, "apk_name":"com.smile.gifmaker",
                "general_trans_info":{}, "mining_type_trigger_list":[116, 109, 192, 0, 38]}]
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
        exp_str = "hit bes_ov_compet_dict: cmatch[700], app_sid[1288_appsid], user_id[1111], adjust bid[90]." 
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        #### 广告2222
        exp_str = "hit bes_ov_compet_dict: cmatch[700], app_sid[1288_appsid], user_id[2222], adjust bid[60]." 
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        #### 广告3333
        exp_str = "hit bes_ov_compet_dict: cmatch[700], app_sid[1288_appsid], user_id[3333], adjust bid[45]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_bes_huawei_compet(self):
        """
        test_bes_huawei_compet
        """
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
                "DYNC_enable_bid_trace": "1",
                "DYNC_enable_apk_name_pv_filter": "1",
                "DYNC_enable_bes_mvp_budget": "1",
                "DYNC_enable_bid_trace": "1",
                "DYNC_enable_adcpm_ratio_traced": "1",
                "DYNC_enable_adcpm_flow_type":"1",
                "DYNC_bes_third_adx_adcpm_ratio":"1",
                "DYNC_bes_mvp_top1_move":"1",
                "DYNC_mvp_add_boost_type_k_field":"1",
                "DYNC_bes_mvp_top_support_simu_log":"1",
                "DYNC_bes_ocpc_to_ocpm_v1":"1",
                "DYNC_bes_ocpc_to_ocpm_v2":"1",
                "DYNC_fix_freq_control_new":"1",
                "DYNC_ocpc_into_k_log":"1",
                "DYNC_enable_mt_comp_level_into_afdbes":"1",
                "DYNC_add_mt_comp_level_kfield":"1",
                "DYNC_mt_comp_level_simu_log":"1",
                "DYNC_add_mt_comp_level_asp_log":"1",
                "DYNC_bes_mt_comp_level_new":"1",
                "DYNC_enable_bes_deeproiq_model":"1",
                "DYNC_enable_mt_comp_blacklist_new":"1",
                "DYNC_add_mt_comp_revert_level":"1",
                "DYNC_bes_compet_boost": "1",
                "DYNC_bes_compet_boost_v2": "1",
                "DYNC_bes_compet_boost_abcs": "1",
                "DYNC_bes_compet_boost_biaoji": "1",
                "DYNC_bes_compet_boost_shuaci":"1",
                "DYNC_bes_adv_adcpm_ratio_switch":"1",
                "DYNC_bes_bidding_ee_v1":"1",
                "DYNC_bes_bidding_ee_v2":"1",
                "DYNC_enable_bes_deviceid_pv_group": "1",
                "DYNC_enable_redis_cluster": "1",
                "DYNC_enable_unified_division": "1",
                "DYNC_rec_reason_us_freq_data": "1",
                "DYNC_enable_call_to_action_tag_asp": "1",
                "DYNC_move_plugin_to_data_prepare_parallel": "1",
                "DYNC_bes_add_boost_log": "1",
                "DYNC_enable_eshow_freq_control": "1",
                "DYNC_eshow_freq_control_fc_support_exit": "1",
                "DYNC_enable_bid_trace": "1",
                "DYNC_enable_ocpc_bid_ratio": "1",
                "DYNC_enable_bes_bid_exit": "1",
                "DYNC_buy_sell_interact_with_redis": 1,
                "DYNC_buy_sell_bid_trunc_v1": 1,
                
                "DYNC_eshow_freq_control_label": "1",
                "DYNC_enable_parse_competition_info": "1",
                "DYNC_ums_srcids": "1",
                "DYNC_bes_third_adx_adcpm_ratio":"1",
                "DYNC_add_user_xbox_center": "1",
                "DYNC_add_bes_related_field": "1",
                "DYNC_bes_compet_boost_v3": "1",
                "DYNC_eshow_freq_control_xbox": "1",
                "DYNC_enable_eshow_media_groupid": "1",
                "DYNC_add_media_groupid_strategy_thr": "1",
                "DYNC_enable_ee_ratio_media_groupid": "1",
                "DYNC_mt_comp_eshow_thr_exit": "1",
                "DYNC_eshow_freq_control_label_new": "1",
                "DYNC_eshow_freq_control_skip_buy_sell": "1",
                "DYNC_enable_adcpm_flow_type":"1",
                "DYNC_adjust_adcpm_ratio_beforehead": "1",
                "DYNC_bes_antou_adjust_beforehead": "1",
                "DYNC_enable_adcpm_ratio_traced": "1",
                "DYNC_fix_media_groupid_thr": "1",
                "DYNC_fix_price_bid_trace_log": "1",
                "DYNC_bes_huawei_sug_bid_price":"1",
                }
        self.t.feedas.setGflag("enable_redis_cluster", "yes")
        self.t.feedas.setGflag("enable_feed_user_xbox_center", "yes")
        self.t.feedas.setGflag("enable_feeduserq")
        self.t.feedas.setGflag("use_user_embedding")
        self.t.feedas.ModifyConfByCfmod("global_params", "redis_cluster_process_expect_run_time", 2)
        self.t.feedas.InsertConfByCfmod("modules", "[phase[4].@module]")
        self.t.feedas.InsertConfByCfmod("modules", "phase[4].module[-1].identifier", "RedisClusterProcessModule")

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_trade_id", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_use_meg_user_trade_new", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_call_to_meg_trade2_asp", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_ocpc_deep_obid_pk", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_ocpc_deep_trans_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_deeproiq_model", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_ocpc_deep_ad_bid_coef_new", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_deeptrans_update_dict", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_deep_coef_add_tu_level", "1")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeptrans_update_dict_srcids", "1092,1251,1288")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_deep_transtypes", "25,26,28")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_bes_levels", "0,1,2,3,4,5,6")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbes_roiq_srcids", "1092,1251,1288")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_srcids", "1092,1251,1288")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_bes_level_list", "0,1,2,3,4,5,6")
        self.t.feedas.ModifyConfByCfmod("global_params", "eshow_freq_control_crowds_table_name", \
                "eshow-freq-control-crowds")
        self.t.feedas.ModifyConfByCfmod("global_params", "eshow_freq_control_crowds_xbox_srcids", "1251,1288,1301,1408")

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]." \
                "plugin_desc[plugin_name=bes_extra_support].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]."\
                "plugin_desc[plugin_name=set_tu_userid_q_bucket].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_adcpm_ratio_exit].alive", 1)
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

        self.mapperdata = FeedAsXboxStubData()
        self.xboxInfo = []
        xboxData = {"status":"0", "result_status":"0", "result": {"eshow_freq_cnt": 4}}
        self.xboxInfo.append(xboxData)
        self.mapperdata.setEshowFreqControlCrowds_MapperData(len(self.xboxInfo), self.xboxInfo)
        self.t.xboxstub.setMapper(self.mapperdata)
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models", "new_predict_phases[phase_name=unified_p" \
                "redict_phase].models[model_name=feedasq].enabled", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_clear_user_lbs_feature", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_get_crowdpackage_appinfo", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_cuid_visit_mode", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_record_visit_mode", "1")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare]."\
                "plugin_desc[plugin_name=set_status_new].plugin_params.minbid", 10)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare].plugin_desc[plugin_name="
                + "interact_with_predictor].alive", "0")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=smart_bid]."\
                "plugin_desc[plugin_name=bes_ocpc_shallow_bid].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare]."\
                "plugin_desc[plugin_name=set_trace_adcpm_ratio].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare].plugin_desc[plugin_name="
                + "interact_with_predictor].alive", "0")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare]."\
                "plugin_desc[plugin_name=set_status_before_predictor].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=smart_bid]." \
                "plugin_desc[plugin_name=bes_ov_compet_boost].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                 "gid_conf[gid=43].stra_desc[name=smart_bid]." \
                "plugin_desc[plugin_name=bes_huawei_compet_boost].alive", 1)

        bes_huawei_compet_dict = BesHuaweiCompetDict()
        bes_huawei_compet_dict.append(**{"cmatch": 700, "app_sid":'1288_appsid', "tu":"1288_tu", "cust_id":1111,
            "mining_type":-2, "bes_huawei_compet_bucket":"[\t1\t1000000000\t-2\t5.0\t3.0\t1.4\t]"})
        bes_huawei_compet_dict.append(**{"cmatch": 700, "app_sid":'1288_appsid', "tu":"1288_tu", "cust_id":2222,
            "mining_type":-2, "bes_huawei_compet_bucket":"[\t1\t1000000000\t-2\t5.0\t2.0\t2.0\t]"})
        bes_huawei_compet_dict.append(**{"cmatch": 700, "app_sid":'1288_appsid', "tu":"1288_tu", "cust_id":3333,
            "mining_type":-2, "bes_huawei_compet_bucket":"[\t1\t1000000000\t-2\t5.0\t1.5\t1.5\t]"})
        self.t.feedas.setReloadFile(BesHuaweiCompetDict, bes_huawei_compet_dict)

        bes_third_adx_adcpm_ratio = BesThirdAdxAdcpmRatio()
        bes_third_adx_adcpm_ratio.append(**{"app_sid":"1288_appsid",
        "tu":"1288_tu", "ad_cpm_ratio":0.66})
        self.t.feedas.setReloadFile(BesThirdAdxAdcpmRatio, bes_third_adx_adcpm_ratio)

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
                "{\"key\":\"sug_bid_price\",\"value\":\"350000\"},"
                "{\"key\":\"increase_ratios\",\"value\":\"%s\"},"
                "{\"key\":\"crowdPackageIds\",\"value\":\"%s\"},"
                "{\"key\":\"appInfo\",\"value\":\"%s\"}]}" % (mt_group, increase_ratios, crowd_package_ids, appinfo)
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict_1)

        feedbsdata = FeedAsFeedProxyStubData()
        update = [\
            {"idea_id":111, "bid":2, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":1111, "plan_id": 111, "unit_id": 111,
                "winfo_id": 111, "match_type": 14, "mining_type": 11,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000, "apk_name":"com.kuaishou.nebula",
                "general_trans_info":{}, "mining_type_trigger_list":[116, 109, 192, 0, 38]},
            {"idea_id":211, "bid":2, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":2222, "plan_id": 211, "unit_id": 211,
                "winfo_id": 211, "match_type": 14, "mining_type":22,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000, "apk_name":"com.smile.gifmaker",
                "general_trans_info":{}, "mining_type_trigger_list":[116, 109, 192, 0, 38]},
            {"idea_id":311, "bid":2, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":3333, "plan_id": 311, "unit_id": 311,
                "winfo_id": 311, "match_type": 15, "mining_type":44,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000, "apk_name":"com.smile.gifmaker",
                "general_trans_info":{}, "mining_type_trigger_list":[116, 109, 192, 0, 38]}]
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

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "hit bes_huawei_compet_dict: cmatch[700], app_sid[1288_appsid], user_id[1111], adjust bid[135]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "hit bes_huawei_compet_dict: cmatch[700], app_sid[1288_appsid], user_id[2222], adjust bid[60]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "hit bes_huawei_compet_dict: cmatch[700], app_sid[1288_appsid], user_id[3333], adjust bid[45]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
