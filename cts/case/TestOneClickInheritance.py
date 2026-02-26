#!/usr/bin/env python
# -*- coding: utf-8 -*-
"""
@author: wangyabin01
@copyright: Baidu Inc
@date: 2023.11
"""
from lib.feedasmodule.feedas_import import *

class TestOneClickInherit(FeedAsCase):
        """
        TestOneClickInherit
        """
        OWNER = "wangyabin01"
        RESTART = False
        quick = ["ALL"]
        slow = []
        daily = []
        #ignorelist = ["test_2"]

        def setUp(self):
                """公用配置等可在这里写"""
                self.t.feedas.setGflag("bda_test")
                confdict = {
                        "DYNC_component_mt": "1",
                        "DYNC_calc_ad_cpm": "1",
                        "DYNC_ad_cpm_layer_fix": "1",
                        "DYNC_get_pic_size_from_feedbs_res": "1",
                        "DYNC_set_as_product_type":"1",
                        "DYNC_bes_target_tag_log": "1",  
                        "DYNC_bes_media_info":"1",  
                        "DYNC_auto_media_update_feedas":"1",  
                        "DYNC_auto_media_feedas_rta": "1",  
                        "DYNC_enable_novel_bid_layer":"1", 
                        "DYNC_bes_gsp_update": "1", 
                        "DYNC_novel_bid_layer_new": "1",
                        "DYNC_proctect_ad_cpm_by_mincpm":"1",
                        "DYNC_proctect_ad_cpm_by_mincpm_fix": "1",
                        "DYNC_bes_proctect_ad_cpm":"1",
                        "DYNC_bes_mingtou_adjust_ratio":"1",
                        "DYNC_adjust_ad_cpm_cmatch_user_id":"1",
                        "DYNC_simulation_pblog": "1",
                        "DYNC_auto_media_update_feedas_v4": "1", 
                        "DYNC_auto_media_update_feedas_v5": "1", 
                        "DYNC_bes_remark_adcpm_update_v1": "1", 
                        "DYNC_bes_remark_adcpm_update_v2": "1", 
                        "DYNC_bes_remark_drop_monitor_url": "1", 
                        "DYNC_bes_remark_add_deeplink_url": "1", 
                        "DYNC_parse_bes_boost_info": "1", 
                        "DYNC_bes_boost_cpmdelta_fix": "1", 
                        "DYNC_bes_boost_support_update": "1", 
                        "DYNC_bes_bs_assistq_xbox": "1", 
                        "DYNC_bes_coldboot_cc_update": "1", 
                        "DYNC_bes_boost_support_split": "1", 
                        "DYNC_bes_boost_support": "1", 
                        "DYNC_bes_deviceid_pv_support_new": "1", 
                        "DYNC_add_bes_boost_log": "1",
                        "DYNC_bes_support_v2": "1",
                        "DYNC_bes_support_under_cpm": "1",
                        "DYNC_bes_under_cpm_simu_log": "1",
                        "DYNC_bes_coldboot_move":"1",
                        "DYNC_bes_support_quit_total":"1",
                        "DYNC_bes_support_quit_total_fix":"1",
                        "DYNC_bes_support_tu_blacklist": "1", 
                        "DYNC_bes_support_order_change": "1", 
                        "DYNC_bes_support_cpm_decay_new": "1", 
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
                        "DYNC_enable_one_click_lift": "0",
                        "DYNC_update_multi_id_consume_map_close_insert": "0",
                        "DYNC_update_multi_id_consume_map_to_list": "1",
                        "DYNC_use_localtime_r": "1",
                        "DYNC_enable_one_click_inherit": "1",
                        "DYNC_enable_one_click_inherit_simu": "1",
                        "DYNC_enable_inherit_info": "1",
                        "DYNC_receive_adv_inheritance_fields": "1",

                        # "DYNC_change_one_click_lift_max_support_ratio":"1",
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
                "req_num_0":2,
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
                self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=43].stra_desc[name=price]." + \
                "plugin_desc[plugin_name=one_click_lift_should_take_effect].alive", 1)
                self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=43].stra_desc[name=truncate]." + \
                "plugin_desc[plugin_name=default_show_control].alive", 1)
                self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=43].stra_desc[name=truncate]." + \
                "plugin_desc[plugin_name=show_control].alive", 1)
                self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=43].stra_desc[name=calc_score]." + \
                "plugin_desc[plugin_name=bind_adv_and_inherit].alive", 1)
                self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=43].stra_desc[name=price]." + \
                "plugin_desc[plugin_name=one_click_inherit_should_take_effect].alive", 1)
 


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
                        "plugin_desc[plugin_name=thr_filter].alive", 0)

                self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                        "gid_conf[gid=43].stra_desc[name=filter]." \
                        "plugin_desc[plugin_name=deeproiq_filter].alive", 0)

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

                #dict info
                bes_tu_user_adcpmdividbarrel = BesTuUserAdcpmDividBarrelDict()
                bes_tu_user_adcpmdividbarrel.append(**{"cmatch": 700, "app_sid":'1288_appsid', 
                "tu":"1288_tu", "adv_id":1381754, "mining_type": 116, 
                "high_level": 2, "adcpm_divid_info": '[\t0\t100000000\t2\t1.5\t1.8\t]'})
                bes_tu_user_adcpmdividbarrel.append(**{"cmatch": 700, "app_sid":'1288_appsid', 
                "tu":"1288_tu", "adv_id":1381755, "mining_type": 116, 
                "high_level":2, "adcpm_divid_info": '[\t0\t100000000\t2\t1.6\t1.9\t]'})
                bes_tu_user_adcpmdividbarrel.append(**{"cmatch": 700, "app_sid":'1288_appsid', 
                "tu":"1288_tu", "adv_id":1381756, "mining_type": 116, "high_level": -2, 
                "adcpm_divid_info": '[\t0\t100000000\t-2\t1.7\t2.0\t]'})
                bes_tu_user_adcpmdividbarrel.append(**{"cmatch": 700, "app_sid":'1288_appsid', 
                "tu":"1288_tu", "adv_id":1381757, "mining_type": -2, "high_level":2, 
                "adcpm_divid_info": '[\t0\t100000000\t2\t1.8\t2.1\t]'})
                bes_tu_user_adcpmdividbarrel.append(**{"cmatch": 700, "app_sid":'1288_appsid', 
                "tu":"*", "adv_id":1381758, "mining_type": 116, 
                "high_level":2, "adcpm_divid_info": '[\t0\t100000000\t2\t1.9\t2.2\t]'}) 
                self.t.feedas.setReloadFile(BesAdjustRatioSupportDict, bes_tu_user_adcpmdividbarrel)
               
        def test_2(self):
            """
            test_2
            now_time: 1682913600 2023-05-01 12:00:00 
            """
            feedbsdata = FeedAsFeedProxyStubData()
            # 1682902800 ??2023-05-01 09:00:00
            # 1682899920 ?? 2023-05-01 08:12:00
            update = [\
            {"idea_id":1, "bid":2000, "ad_type":188, "bid_type": 3, "trans_type": 1,
                    "user_id":1381757, "plan_id": 123, "unit_id": 1142,
                    "winfo_id": 1143, "match_type": 14, "mining_type": 116,
                    "ocpc_level":2, "ocpc_bid":1800, "roi_q_value":100000,
                    "inheritor_state": 2, "unit_ids_inherited_from": [2, 1002, 3002],
                    "general_trans_info": {"inherit_status": 1, "attribute_list": 1, "lift_budget_id": 111,
                    "lift_budget": 1000, "lift_start_time": 1682910000},
                    "mining_type_trigger_list":[116, 109, 0, 38], 
                    "adv_consume_t_list":[{"budget_id":0, "plan_consume": 280}]},
                    
            {"idea_id":2, "bid":2000, "ad_type":188, "bid_type": 3, "trans_type": 1,
                    "user_id":111, "plan_id": 234, "unit_id": 2,
                    "winfo_id": 1143, "match_type": 14, "mining_type": 116,
                    "ocpc_level":2, "ocpc_bid":1800, "roi_q_value":100000,
                    "general_trans_info":{"is_being_inherited": True, "attribute_list": 1, "lift_budget_id": 111,
                    "lift_budget": 1000, "lift_start_time": 1682899920},
                    "mining_type_trigger_list":[116, 109, 0, 38], 
                    "adv_consume_t_list":[{"budget_id":0, "plan_consume": 280}]},
                    
            {"idea_id":3, "bid":2000, "ad_type":188, "bid_type": 3, "trans_type": 1,
                    "user_id":3, "plan_id": 3, "unit_id": 3,
                    "winfo_id": 1143, "match_type": 14, "mining_type": 116,
                    "ocpc_level":2, "ocpc_bid":1800, "roi_q_value":100000,
                    "general_trans_info":{"attribute_list": 1, "lift_budget_id": 111,
                    "lift_budget": 1000, "lift_start_time": 1682899920},
                    "mining_type_trigger_list":[116, 109, 0, 38], 
                    "adv_consume_t_list":[{"budget_id":0, "plan_consume": 280}]},
                    
            {"idea_id":4, "bid":2000, "ad_type":188, "bid_type": 3, "trans_type": 1,
                    "user_id":4, "plan_id": 4, "unit_id": 4,
                    "winfo_id": 1143, "match_type": 14, "mining_type": 116,
                    "ocpc_level":2, "ocpc_bid":1800, "roi_q_value":100000,
                    "general_trans_info":{"attribute_list": 1, "lift_budget_id": 111,
                    "lift_budget": 1000, "lift_start_time": 1682899920},
                    "mining_type_trigger_list":[116, 109, 0, 38], 
                    "adv_consume_t_list":[{"budget_id":0, "plan_consume": 280}]},
                    
            {"idea_id":5, "bid":2000, "ad_type":188, "bid_type": 3, "trans_type": 1,
                    "user_id":5, "plan_id": 5, "unit_id": 5,
                    "winfo_id": 1143, "match_type": 14, "mining_type": 116,
                    "ocpc_level":2, "ocpc_bid":1800, "roi_q_value":100000,
                    "general_trans_info":{"attribute_list": 1, "lift_budget_id": 111,
                    "lift_budget": 1000, "lift_start_time": 1682899920},
                    "mining_type_trigger_list":[116, 109, 0, 38], 
                    "adv_consume_t_list":[{"budget_id":0, "plan_consume": 280}]}
                    ]
            
            
            idea_ctrq_dict = idea_ctrq()
            idea_ctrq_dict.append(**{"idea_id":234, "ctrq":35000})
            idea_ctrq_dict.append(**{"idea_id":114, "ctrq":30000})
            idea_ctrq_dict.append(**{"idea_id":3, "ctrq":25000})
            idea_ctrq_dict.append(**{"idea_id":4, "ctrq":20000})
            self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)
            # ### roiq
            results = [\
                    {"instance_error_no": 0, "instance_results":\
                    [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.02, "pv": 1, "is_pv_conf": False}]},

                    {"instance_error_no": 0, "instance_results":\
                    [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.04, "pv": 1, "is_pv_conf": False}]},

                    {"instance_error_no": 0, "instance_results":\
                    [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.02, "pv": 1, "is_pv_conf": False}]},

                    {"instance_error_no": 0, "instance_results":\
                    [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.02, "pv": 1, "is_pv_conf": False}]},

                    {"instance_error_no": 0, "instance_results":\
                    [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.02, "pv": 1, "is_pv_conf": False}]}]
            self.t.new_predictor_stub.setFeedBesRoiqData(results)

            feedbsdata.setAd(len(update), update)
            self.t.feedproxystub.setFPData(feedbsdata)

            ratio_dict = OneClickLiftTuUseridSupportRatioDict()
            ratio_dict.append(**{"tu":"123", "cmatch":794, "userid":123, "ratio":0.9})
            ratio_dict.append(**{"tu":"*", "cmatch":700, "userid":111, "ratio":1.2})
            self.t.feedas.setReloadFile(OneClickLiftTuUseridSupportRatioDict, ratio_dict)


            inherit_dict = OneClickInheritPlanMaxConsumeDict()
            inherit_dict.append(**{"dim":1, "adid":0, "trans_type":"*", "p_conv":20,
                 "p_deep_conv":4, "max_comsume":100000})
            self.t.feedas.setReloadFile(OneClickInheritPlanMaxConsumeDict, inherit_dict)


            hyper_dict = OneClickLiftPidHyperparameterDict()
            hyper_dict.append(**{"id":0, "kp":1.0, "ki":0.1, "kd":0.01})
            self.t.feedas.setReloadFile(OneClickLiftPidHyperparameterDict, hyper_dict)

            distribution_dict = OneClickLiftChargeDistributionDict()
            for hour in range(24):
                for min in range(12):
                    distribution_dict.append(**{"hour":hour, "minute":min * 5, "entity_id":0, "charge":2000})
            self.t.feedas.setReloadFile(OneClickLiftChargeDistributionDict, distribution_dict)

            self.t.feedas.setGflag("enable_one_click_lift", "yes")
            self.t.feedas.setGflag("bda_test", "yes")

            # 1682654400 2023-04-28 12:00:00
            redisdata = FeedAsRedisStubData(self.mp.m.env_num)

            #redis_value.appendf("%llu_%f_%f_%f", now_time, adv->one_click_lift_pid_ratio, current_gap, last_gap);
            #redis_key.appendf("%s_%llu_%llu", ONE_CLICK_LIFT_CACHE_PREFIX, adv->plan_id, adv->lift_start_time);
            key_1 = "lift_123_1682910000"
            # 1682913360:2023-05-01 11:56:00
            update_1 = "1682913360_0.15_0.1_0.2"
            redisdata.setOneClickLiftData(key_1, update_1)
            key_2 = "lift_234_1682910000"
            #1682913240 2023-05-01 11:54:00
            update_2 = "1682913240_0.15_0.1_0.2"
            redisdata.setOneClickLiftData(key_2, update_2)



            #### ctrq
            idea_ctrq_dict = idea_ctrq()
            idea_ctrq_dict.append(**{"idea_id":1, "ctrq":100000})
            idea_ctrq_dict.append(**{"idea_id":2, "ctrq":110000})
            idea_ctrq_dict.append(**{"idea_id":3, "ctrq":102000})
            idea_ctrq_dict.append(**{"idea_id":4, "ctrq":100100})
            idea_ctrq_dict.append(**{"idea_id":5, "ctrq":200000})
            #### roiq
            results = [\
            {"instance_error_no": 0, "instance_results":\
            [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.02, "pv": 1, "is_pv_conf": False}]},
            {"instance_error_no": 0, "instance_results":\
            [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.02, "pv": 1, "is_pv_conf": False}]},
            {"instance_error_no": 0, "instance_results":\
            [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.02, "pv": 1, "is_pv_conf": False}]},
            {"instance_error_no": 0, "instance_results":\
            [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.02, "pv": 1, "is_pv_conf": False}]},
            {"instance_error_no": 0, "instance_results":\
            [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.02, "pv": 1, "is_pv_conf": False}]}]
            self.t.new_predictor_stub.setFeedBesRoiqData(results)

            #dnnbesq
            results = [{"instance_error_no": 0, "instance_results": [
                    {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.244, "pv": 1, "is_pv_conf": False}]},
                    {"instance_error_no": 0, "instance_results": [
                    {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.244, "pv": 1, "is_pv_conf": False}]},
                    {"instance_error_no": 0, "instance_results": [
                    {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.244, "pv": 1, "is_pv_conf": False}]},
                    {"instance_error_no": 0, "instance_results": [
                    {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.244, "pv": 1, "is_pv_conf": False}]},
                    {"instance_error_no": 0, "instance_results": [
                    {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.244, "pv": 1, "is_pv_conf": False}]}]
            self.t.new_predictor_stub.setFeeddnnbesqData(results)

            self.t.feedas.restart()
            self.t.tester.sendReq()
            exp_str_list = [
                "one_click_inherit adv ideaid:1 get inherit_status:1.",
                "one_click_inherit idea_id[1] is being inherited [0] inheritor state [2]",
                "one_click_inherit adv ideaid:2 get inherit_status:0.",
                "one_click_inherit idea_id[2] is being inherited [0] inheritor state [0]",
                "one_click_inherit adv ideaid:3 get inherit_status:0.",
                "one_click_inherit idea_id[3] is being inherited [0] inheritor state [0]",
                "one_click_inherit adv ideaid:4 get inherit_status:0.",
                "one_click_inherit idea_id[4] is being inherited [0] inheritor state [0]",
                "one_click_inherit adv ideaid:5 get inherit_status:0.",
                "one_click_inherit idea_id[5] is being inherited [0] inheritor state [0]",
                "one_click_inherit bind_adv_and_inherit start, gid: 43, run_level: 1",
                "one_click_inherit parent_unit_id2adv_item added unit_id[1142]",
                "one_click_inherit parent_unit_id2adv_item added unit_id[2]",
                "one_click_inherit parent_unit_id2adv_item added unit_id[5]",
                "one_click_inherit parent_unit_id2adv_item added unit_id[3]",
                "one_click_inherit parent_unit_id2adv_item added unit_id[4]",
                "one_click_inherit is_inheritor idea_id[1] is being inherited [0] inheritor state [2]",
                "one_click_inherit is_plan_consume_exceeds_thr: Checking for adv[1]",
                "one_click_inherit is_plan_consume_exceeds_thr: Thresholds found - p_conv: 20," \
                        " p_deep_conv: 4, max_consume: 100000",
                "one_click_inherit is_plan_consume_exceeds_thr: Thresholds applied for adv[1]",
                "one_click_inherit ocpc/ocpm verification passed, child ideaid[1] parent ideaid[2]",
                "one_click_inherit bind_adv_and_inherit skipped adv[2]: inherit_status=0, " \
                        "inherited_from_size=0, rank=2, as_truncate_num=3",
                "one_click_inherit bind_adv_and_inherit skipped adv[5]: inherit_status=0, " \
                        "inherited_from_size=0, rank=3, as_truncate_num=3",
                "one_click_inherit bind_adv_and_inherit skipped adv[3]: inherit_status=0, " \
                        "inherited_from_size=0, rank=4, as_truncate_num=3",
                "one_click_inherit bind_adv_and_inherit skipped adv[4]: inherit_status=0, " \
                        "inherited_from_size=0, rank=5, as_truncate_num=3",
                "one_click_inherit bind_adv_and_inherit end",
                "one_click_inherit enter one_click_inherit_should_take_effect",
                "one_click_inherit advlist print before one_click_inherit_should_take_effect, advlist.size:5",
                "one_click_inherit is_inheritor idea_id[1] is being inherited [0] inheritor state [2]",
                "one_click_inherit is_inheritor idea_id[2] is being inherited [0] inheritor state [0]",
                "one_click_inherit winning_unitid2adv_item added unit_id[2]",
                "one_click_inherit is_inheritor idea_id[5] is being inherited [0] inheritor state [0]",
                "one_click_inherit winning_unitid2adv_item added unit_id[5]",
                "one_click_inherit is_inheritor idea_id[1] is being inherited [0] inheritor state [2]",
                "one_click_inherit Entering reuse_inherited_value",
                "one_click_inherit Parent(unit_id[2]) ad found and processed for unit_id[1142]",
                "one_click_inherit advs_to_be_deleted deleting ad: unit_id[2]",
                "one_click_inherit advlist print after one_click_lift_should_take_effect, advlist.size:4",
                "one_click_inherit exit one_click_inherit_should_take_effect",
                "one_click_inherit adv:1 kfield add inherit_status:1.",
                "one_click_inherit adv:1 kfield add inheritor_state:5.",
                "one_click_inherit adv:5 kfield add inherit_status:0.",
                "one_click_inherit adv:5 kfield add inheritor_state:0.",
                "one_click_inherit adv[1] im_ad_print set inheritor_state[5] final_unit_id_inherited_from[2]",
                "one_click_inherit ad_extra_info_pb set inherit_status:1 inheritor_state:5 for adv:1.",
                "one_click_inherit ad_extra_info_pb set inherit_status:0 inheritor_state:0 for adv:5.",
                "one_click_inherit simulation[{\"i_state\":5,\"i_status\":1,\"p_unit\":2,\"p_units\":\"2\"}]",
                "one_click_inherit simulation[{\"i_state\":5,\"i_status\":1,\"p_unit\":2,\"p_units\":\"2\"}]"
            ]
            for exp in exp_str_list:
                AssertTrue(self.t.checker.checkWfLogfromStr(exp))


        def test_only_q(self):
            """
            test_2
            now_time: 1682913600 2023-05-01 12:00:00 
            """
            feedbsdata = FeedAsFeedProxyStubData()
            # 1682902800 ??2023-05-01 09:00:00
            # 1682899920 ?? 2023-05-01 08:12:00
            update = [\
            {"idea_id":1, "bid":2000, "ad_type":188, "bid_type": 3, "trans_type": 1,
                    "user_id":1381757, "plan_id": 123, "unit_id": 1142,
                    "winfo_id": 1143, "match_type": 14, "mining_type": 116,
                    "ocpc_level":2, "ocpc_bid":1800, "roi_q_value":100000,
                    "inheritor_state": 2, "unit_ids_inherited_from": [2, 1002, 3002],
                    "general_trans_info": {"inherit_status": 1, "attribute_list": 1, "lift_budget_id": 111,
                    "lift_budget": 1000, "lift_start_time": 1682910000},
                    "mining_type_trigger_list":[116, 109, 0, 38], 
                    "adv_consume_t_list":[{"budget_id":0, "plan_consume": 280}]},
                    
            {"idea_id":2, "bid":2000, "ad_type":188, "bid_type": 3, "trans_type": 1,
                    "user_id":111, "plan_id": 234, "unit_id": 2,
                    "winfo_id": 1143, "match_type": 14, "mining_type": 116,
                    "ocpc_level":2, "ocpc_bid":1800, "roi_q_value":100000,
                    "general_trans_info":{"is_being_inherited": True, "attribute_list": 1, "lift_budget_id": 111,
                    "lift_budget": 1000, "lift_start_time": 1682899920},
                    "mining_type_trigger_list":[116, 109, 0, 38], 
                    "adv_consume_t_list":[{"budget_id":0, "plan_consume": 280}]},
                    
            {"idea_id":3, "bid":2000, "ad_type":188, "bid_type": 3, "trans_type": 1,
                    "user_id":3, "plan_id": 3, "unit_id": 3,
                    "winfo_id": 1143, "match_type": 14, "mining_type": 116,
                    "ocpc_level":2, "ocpc_bid":1800, "roi_q_value":100000,
                    "general_trans_info":{"attribute_list": 1, "lift_budget_id": 111,
                    "lift_budget": 1000, "lift_start_time": 1682899920},
                    "mining_type_trigger_list":[116, 109, 0, 38], 
                    "adv_consume_t_list":[{"budget_id":0, "plan_consume": 280}]},
                    
            {"idea_id":4, "bid":2000, "ad_type":188, "bid_type": 3, "trans_type": 1,
                    "user_id":4, "plan_id": 4, "unit_id": 4,
                    "winfo_id": 1143, "match_type": 14, "mining_type": 116,
                    "ocpc_level":2, "ocpc_bid":1800, "roi_q_value":100000,
                    "general_trans_info":{"attribute_list": 1, "lift_budget_id": 111,
                    "lift_budget": 1000, "lift_start_time": 1682899920},
                    "mining_type_trigger_list":[116, 109, 0, 38], 
                    "adv_consume_t_list":[{"budget_id":0, "plan_consume": 280}]},
                    
            {"idea_id":5, "bid":2000, "ad_type":188, "bid_type": 3, "trans_type": 1,
                    "user_id":5, "plan_id": 5, "unit_id": 5,
                    "winfo_id": 1143, "match_type": 14, "mining_type": 116,
                    "ocpc_level":2, "ocpc_bid":1800, "roi_q_value":100000,
                    "general_trans_info":{"attribute_list": 1, "lift_budget_id": 111,
                    "lift_budget": 1000, "lift_start_time": 1682899920},
                    "mining_type_trigger_list":[116, 109, 0, 38], 
                    "adv_consume_t_list":[{"budget_id":0, "plan_consume": 280}]}
                    ]
            
            self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_one_click_inherit", "0")
            self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_one_click_inherit_only_q", "1")
            self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=43].stra_desc[name=smart_bid]." + \
                "plugin_desc[plugin_name=bind_adv_and_inherit_only_q].alive", 1)
            idea_ctrq_dict = idea_ctrq()
            idea_ctrq_dict.append(**{"idea_id":234, "ctrq":35000})
            idea_ctrq_dict.append(**{"idea_id":114, "ctrq":30000})
            idea_ctrq_dict.append(**{"idea_id":1, "ctrq":10})
            idea_ctrq_dict.append(**{"idea_id":2, "ctrq":990000})
            idea_ctrq_dict.append(**{"idea_id":4, "ctrq":20000})
            self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)

            feedbsdata.setAd(len(update), update)
            self.t.feedproxystub.setFPData(feedbsdata)

            ratio_dict = OneClickLiftTuUseridSupportRatioDict()
            ratio_dict.append(**{"tu":"123", "cmatch":794, "userid":123, "ratio":0.9})
            ratio_dict.append(**{"tu":"*", "cmatch":700, "userid":111, "ratio":1.2})
            self.t.feedas.setReloadFile(OneClickLiftTuUseridSupportRatioDict, ratio_dict)


            inherit_dict = OneClickInheritPlanMaxConsumeDict()
            inherit_dict.append(**{"dim":1, "adid":0, "trans_type":"*", "p_conv":20,
                 "p_deep_conv":4, "max_comsume":100000})
            self.t.feedas.setReloadFile(OneClickInheritPlanMaxConsumeDict, inherit_dict)


            hyper_dict = OneClickLiftPidHyperparameterDict()
            hyper_dict.append(**{"id":0, "kp":1.0, "ki":0.1, "kd":0.01})
            self.t.feedas.setReloadFile(OneClickLiftPidHyperparameterDict, hyper_dict)

            distribution_dict = OneClickLiftChargeDistributionDict()
            for hour in range(24):
                for min in range(12):
                    distribution_dict.append(**{"hour":hour, "minute":min * 5, "entity_id":0, "charge":2000})
            self.t.feedas.setReloadFile(OneClickLiftChargeDistributionDict, distribution_dict)

            self.t.feedas.setGflag("enable_one_click_lift", "yes")
            self.t.feedas.setGflag("bda_test", "yes")

            # 1682654400 2023-04-28 12:00:00
            redisdata = FeedAsRedisStubData(self.mp.m.env_num)

            #redis_value.appendf("%llu_%f_%f_%f", now_time, adv->one_click_lift_pid_ratio, current_gap, last_gap);
            #redis_key.appendf("%s_%llu_%llu", ONE_CLICK_LIFT_CACHE_PREFIX, adv->plan_id, adv->lift_start_time);
            key_1 = "lift_123_1682910000"
            # 1682913360:2023-05-01 11:56:00
            update_1 = "1682913360_0.15_0.1_0.2"
            redisdata.setOneClickLiftData(key_1, update_1)
            key_2 = "lift_234_1682910000"
            #1682913240 2023-05-01 11:54:00
            update_2 = "1682913240_0.15_0.1_0.2"
            redisdata.setOneClickLiftData(key_2, update_2)



            #### ctrq
            idea_ctrq_dict = idea_ctrq()
            idea_ctrq_dict.append(**{"idea_id":1, "ctrq":100000})
            idea_ctrq_dict.append(**{"idea_id":2, "ctrq":110000})
            idea_ctrq_dict.append(**{"idea_id":3, "ctrq":102000})
            idea_ctrq_dict.append(**{"idea_id":4, "ctrq":100100})
            idea_ctrq_dict.append(**{"idea_id":5, "ctrq":200000})
            #### roiq
            results = [\
            {"instance_error_no": 0, "instance_results":\
            [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.02, "pv": 1, "is_pv_conf": False}]},
            {"instance_error_no": 0, "instance_results":\
            [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.02, "pv": 1, "is_pv_conf": False}]},
            {"instance_error_no": 0, "instance_results":\
            [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.02, "pv": 1, "is_pv_conf": False}]},
            {"instance_error_no": 0, "instance_results":\
            [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.02, "pv": 1, "is_pv_conf": False}]},
            {"instance_error_no": 0, "instance_results":\
            [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.02, "pv": 1, "is_pv_conf": False}]}]
            self.t.new_predictor_stub.setFeedBesRoiqData(results)

            #dnnbesq
            results = [{"instance_error_no": 0, "instance_results": [
                    {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.244, "pv": 1, "is_pv_conf": False}]},
                    {"instance_error_no": 0, "instance_results": [
                    {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.244, "pv": 1, "is_pv_conf": False}]},
                    {"instance_error_no": 0, "instance_results": [
                    {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.244, "pv": 1, "is_pv_conf": False}]},
                    {"instance_error_no": 0, "instance_results": [
                    {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.244, "pv": 1, "is_pv_conf": False}]},
                    {"instance_error_no": 0, "instance_results": [
                    {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.244, "pv": 1, "is_pv_conf": False}]}]
            self.t.new_predictor_stub.setFeeddnnbesqData(results)

            self.t.feedas.restart()
            self.t.tester.sendReq()
            exp_str_list = [
                "one_click_inherit adv ideaid:1 get inherit_status:1.",
                "one_click_inherit idea_id[1] is being inherited [0] inheritor state [2]",
                "one_click_inherit adv ideaid:2 get inherit_status:0.",
                "one_click_inherit idea_id[2] is being inherited [0] inheritor state [0]",
                "one_click_inherit adv ideaid:3 get inherit_status:0.",
                "one_click_inherit idea_id[3] is being inherited [0] inheritor state [0]",
                "one_click_inherit adv ideaid:4 get inherit_status:0.",
                "one_click_inherit idea_id[4] is being inherited [0] inheritor state [0]",
                "one_click_inherit adv ideaid:5 get inherit_status:0.",
                "one_click_inherit idea_id[5] is being inherited [0] inheritor state [0]",
                "one_click_inherit bind_adv_and_inherit start, gid: 43, run_level: 1",
                "one_click_inherit parent_unit_id2adv_item added unit_id[2]",
                "one_click_inherit parent_unit_id2adv_item added unit_id[3]",
                "one_click_inherit parent_unit_id2adv_item added unit_id[5]",
                "one_click_inherit parent_unit_id2adv_item added unit_id[4]",
                "one_click_inherit parent_unit_id2adv_item added unit_id[1142]",
                "one_click_inherit bind_adv_and_inherit skipped adv[2]: inherit_status=0, " \
                        "inherited_from_size=0, rank=1, as_truncate_num=3",
                "one_click_inherit bind_adv_and_inherit skipped adv[3]: inherit_status=0, " \
                        "inherited_from_size=0, rank=2, as_truncate_num=3",
                "one_click_inherit bind_adv_and_inherit skipped adv[5]: inherit_status=0, " \
                        "inherited_from_size=0, rank=3, as_truncate_num=3",
                "one_click_inherit bind_adv_and_inherit skipped adv[4]: inherit_status=0, " \
                        "inherited_from_size=0, rank=4, as_truncate_num=3",
                "one_click_inherit is_inheritor idea_id[1] is being inherited [0] inheritor state [2]",
                "one_click_inherit is_plan_consume_exceeds_thr: Checking for adv[1]",
                "one_click_inherit is_plan_consume_exceeds_thr: Thresholds found - p_conv: 20," \
                        " p_deep_conv: 4, max_consume: 100000",
                "one_click_inherit is_plan_consume_exceeds_thr: Thresholds applied for adv[1]",
                "one_click_inherit bind_adv_and_inherit_base The pre-check of inheritance passes, try to inherit",
                "one_click_inherit ocpc/ocpm verification passed, child ideaid[1] parent ideaid[2]",
                "one_click_inherit select_adv_with_max_q: New max Q found, unit_id[2] " \
                        "q[19800000000] ctrq[990000]roiq[20000] deeproiq[0]",
                "one_click_inherit reuse_inherited_value: Start for inheritor adv[1]",
                "one_click_inherit before roiq inheritance float_bid:[0.000000]",
                "one_click_inherit after roiq inheritance float_bid:[0.000000], parent_roiq[20000], child_roiq[20000]",
                "one_click_inherit bind_adv_and_inherit inheritor adv[1] inherited from adv[2] (unit_id[2])",
                "one_click_inherit bind_adv_and_inherit end",
                "one_click_inherit enter one_click_inherit_should_take_effect",
                "one_click_inherit adv:1 kfield add inherit_status:1.",
                "one_click_inherit adv:1 kfield add inheritor_state:5.",
                "one_click_inherit adv:2 kfield add inherit_status:0.",
                "one_click_inherit adv:2 kfield add inheritor_state:0.",
                "one_click_inherit adv[1] im_ad_print set inheritor_state[5] final_unit_id_inherited_from[0]",
                "one_click_inherit ad_extra_info_pb set inherit_status:1 inheritor_state:5 for adv:1.",
                "one_click_inherit ad_extra_info_pb set inherit_status:0 inheritor_state:0 for adv:2.",
                "one_click_inherit simulation[{\"i_state\":5,\"i_status\":1,\"p_unit\":0,\"p_units\":\"2\"}]",
                "one_click_inherit simulation[{\"i_state\":5,\"i_status\":1,\"p_unit\":0,\"p_units\":\"2\"}]"
            ]
            for exp in exp_str_list:
                AssertTrue(self.t.checker.checkWfLogfromStr(exp))


        def test_ctrq_black(self):
            """
            test_2
            now_time: 1682913600 2023-05-01 12:00:00 
            """
            feedbsdata = FeedAsFeedProxyStubData()
            # 1682902800 ??2023-05-01 09:00:00
            # 1682899920 ?? 2023-05-01 08:12:00
            update = [\
            {"idea_id":1, "bid":2000, "ad_type":188, "bid_type": 3, "trans_type": 1,
                    "user_id":1381757, "plan_id": 123, "unit_id": 1142,
                    "winfo_id": 1143, "match_type": 14, "mining_type": 116,
                    "ocpc_level":2, "ocpc_bid":1800, "roi_q_value":100000,
                    "inheritor_state": 2, "unit_ids_inherited_from": [2, 1002, 3002],
                    "general_trans_info": {"inherit_status": 1, "attribute_list": 1, "lift_budget_id": 111,
                    "lift_budget": 1000, "lift_start_time": 1682910000},
                    "mining_type_trigger_list":[116, 109, 0, 38], 
                    "adv_consume_t_list":[{"budget_id":0, "plan_consume": 280}]},
                    
            {"idea_id":2, "bid":2000, "ad_type":188, "bid_type": 3, "trans_type": 1,
                    "user_id":111, "plan_id": 234, "unit_id": 2,
                    "winfo_id": 1143, "match_type": 14, "mining_type": 116,
                    "ocpc_level":2, "ocpc_bid":1800, "roi_q_value":100000,
                    "general_trans_info":{"is_being_inherited": True, "attribute_list": 1, "lift_budget_id": 111,
                    "lift_budget": 1000, "lift_start_time": 1682899920},
                    "mining_type_trigger_list":[116, 109, 0, 38], 
                    "adv_consume_t_list":[{"budget_id":0, "plan_consume": 280}]},
                    
            {"idea_id":3, "bid":2000, "ad_type":188, "bid_type": 3, "trans_type": 1,
                    "user_id":3, "plan_id": 3, "unit_id": 3,
                    "winfo_id": 1143, "match_type": 14, "mining_type": 116,
                    "ocpc_level":2, "ocpc_bid":1800, "roi_q_value":100000,
                    "general_trans_info":{"attribute_list": 1, "lift_budget_id": 111,
                    "lift_budget": 1000, "lift_start_time": 1682899920},
                    "mining_type_trigger_list":[116, 109, 0, 38], 
                    "adv_consume_t_list":[{"budget_id":0, "plan_consume": 280}]},
                    
            {"idea_id":4, "bid":2000, "ad_type":188, "bid_type": 3, "trans_type": 1,
                    "user_id":4, "plan_id": 4, "unit_id": 4,
                    "winfo_id": 1143, "match_type": 14, "mining_type": 116,
                    "ocpc_level":2, "ocpc_bid":1800, "roi_q_value":100000,
                    "general_trans_info":{"attribute_list": 1, "lift_budget_id": 111,
                    "lift_budget": 1000, "lift_start_time": 1682899920},
                    "mining_type_trigger_list":[116, 109, 0, 38], 
                    "adv_consume_t_list":[{"budget_id":0, "plan_consume": 280}]},
                    
            {"idea_id":5, "bid":2000, "ad_type":188, "bid_type": 3, "trans_type": 1,
                    "user_id":5, "plan_id": 5, "unit_id": 5,
                    "winfo_id": 1143, "match_type": 14, "mining_type": 116,
                    "ocpc_level":2, "ocpc_bid":1800, "roi_q_value":100000,
                    "general_trans_info":{"attribute_list": 1, "lift_budget_id": 111,
                    "lift_budget": 1000, "lift_start_time": 1682899920},
                    "mining_type_trigger_list":[116, 109, 0, 38], 
                    "adv_consume_t_list":[{"budget_id":0, "plan_consume": 280}]}
                    ]
            
            self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_one_click_inherit", "0")
            self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_one_click_inherit_only_q", "1")
            self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_one_click_inherit_ctrq_black", "1")
            self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_one_click_inherit_asp_parent_unitid", "1")

            self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=43].stra_desc[name=smart_bid]." + \
                "plugin_desc[plugin_name=bind_adv_and_inherit_only_q].alive", 1)
            idea_ctrq_dict = idea_ctrq()
            idea_ctrq_dict.append(**{"idea_id":234, "ctrq":35000})
            idea_ctrq_dict.append(**{"idea_id":114, "ctrq":30000})
            idea_ctrq_dict.append(**{"idea_id":1, "ctrq":10})
            idea_ctrq_dict.append(**{"idea_id":2, "ctrq":990000})
            idea_ctrq_dict.append(**{"idea_id":4, "ctrq":20000})
            self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)

            feedbsdata.setAd(len(update), update)
            self.t.feedproxystub.setFPData(feedbsdata)

            ratio_dict = OneClickLiftTuUseridSupportRatioDict()
            ratio_dict.append(**{"tu":"123", "cmatch":794, "userid":123, "ratio":0.9})
            ratio_dict.append(**{"tu":"*", "cmatch":700, "userid":111, "ratio":1.2})
            self.t.feedas.setReloadFile(OneClickLiftTuUseridSupportRatioDict, ratio_dict)


            inherit_dict = OneClickInheritPlanMaxConsumeDict()
            inherit_dict.append(**{"dim":1, "adid":0, "trans_type":"*", "p_conv":20,
                 "p_deep_conv":4, "max_comsume":100000})
            self.t.feedas.setReloadFile(OneClickInheritPlanMaxConsumeDict, inherit_dict)

            inherit_ctrq_black_dict = OneClickInheritCtrqBlackDict()
            inherit_ctrq_black_dict.append(**{"dim":1, "id":672, "is_black":1})
            inherit_ctrq_black_dict.append(**{"dim":1, "id":700, "is_black":1})
            self.t.feedas.setReloadFile(OneClickInheritCtrqBlackDict, inherit_ctrq_black_dict)

            hyper_dict = OneClickLiftPidHyperparameterDict()
            hyper_dict.append(**{"id":0, "kp":1.0, "ki":0.1, "kd":0.01})
            self.t.feedas.setReloadFile(OneClickLiftPidHyperparameterDict, hyper_dict)

            distribution_dict = OneClickLiftChargeDistributionDict()
            for hour in range(24):
                for min in range(12):
                    distribution_dict.append(**{"hour":hour, "minute":min * 5, "entity_id":0, "charge":2000})
            self.t.feedas.setReloadFile(OneClickLiftChargeDistributionDict, distribution_dict)

            self.t.feedas.setGflag("enable_one_click_lift", "yes")
            self.t.feedas.setGflag("bda_test", "yes")

            # 1682654400 2023-04-28 12:00:00
            redisdata = FeedAsRedisStubData(self.mp.m.env_num)

            #redis_value.appendf("%llu_%f_%f_%f", now_time, adv->one_click_lift_pid_ratio, current_gap, last_gap);
            #redis_key.appendf("%s_%llu_%llu", ONE_CLICK_LIFT_CACHE_PREFIX, adv->plan_id, adv->lift_start_time);
            key_1 = "lift_123_1682910000"
            # 1682913360:2023-05-01 11:56:00
            update_1 = "1682913360_0.15_0.1_0.2"
            redisdata.setOneClickLiftData(key_1, update_1)
            key_2 = "lift_234_1682910000"
            #1682913240 2023-05-01 11:54:00
            update_2 = "1682913240_0.15_0.1_0.2"
            redisdata.setOneClickLiftData(key_2, update_2)



            #### ctrq
            idea_ctrq_dict = idea_ctrq()
            idea_ctrq_dict.append(**{"idea_id":1, "ctrq":100000})
            idea_ctrq_dict.append(**{"idea_id":2, "ctrq":110000})
            idea_ctrq_dict.append(**{"idea_id":3, "ctrq":102000})
            idea_ctrq_dict.append(**{"idea_id":4, "ctrq":100100})
            idea_ctrq_dict.append(**{"idea_id":5, "ctrq":200000})
            #### roiq
            results = [\
            {"instance_error_no": 0, "instance_results":\
            [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.02, "pv": 1, "is_pv_conf": False}]},
            {"instance_error_no": 0, "instance_results":\
            [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.04, "pv": 1, "is_pv_conf": False}]},
            {"instance_error_no": 0, "instance_results":\
            [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.02, "pv": 1, "is_pv_conf": False}]},
            {"instance_error_no": 0, "instance_results":\
            [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.02, "pv": 1, "is_pv_conf": False}]},
            {"instance_error_no": 0, "instance_results":\
            [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.02, "pv": 1, "is_pv_conf": False}]}]
            self.t.new_predictor_stub.setFeedBesRoiqData(results)

            #dnnbesq
            results = [{"instance_error_no": 0, "instance_results": [
                    {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.244, "pv": 1, "is_pv_conf": False}]},
                    {"instance_error_no": 0, "instance_results": [
                    {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.244, "pv": 1, "is_pv_conf": False}]},
                    {"instance_error_no": 0, "instance_results": [
                    {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.244, "pv": 1, "is_pv_conf": False}]},
                    {"instance_error_no": 0, "instance_results": [
                    {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.244, "pv": 1, "is_pv_conf": False}]},
                    {"instance_error_no": 0, "instance_results": [
                    {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.244, "pv": 1, "is_pv_conf": False}]}]
            self.t.new_predictor_stub.setFeeddnnbesqData(results)

            self.t.feedas.restart()
            self.t.tester.sendReq()
            exp_str_list = [
                "one_click_inherit cmatch [700] appsid[1288_appsid] tu[1288_tu] is_inherit_" \
                        "ctrq_black[1] hit OneClickInheritCtrqBlackDict",
                "one_click_inherit ctrq black select_adv_with_max_q: unit_id[2] parent_Q[40000]" \
                        " child_Q[20000] ctrq[990000]roiq[40000] deeproiq[0]",
                "one_click_inherit ctrq_black adv ideaid[1] ctrq[10] does not take effect inheritance",
                "one_click_inherit set child_adv[1142] final_unit_id_inherited_from to parent_adv->unit_id[2]"
            ]
            for exp in exp_str_list:
                AssertTrue(self.t.checker.checkWfLogfromStr(exp))

        def test_print_asp_fileds(self):
            """
            test_2
            now_time: 1682913600 2023-05-01 12:00:00 
            """
            feedbsdata = FeedAsFeedProxyStubData()
            # 1682902800 ??2023-05-01 09:00:00
            # 1682899920 ?? 2023-05-01 08:12:00
            update = [\
            {"idea_id":1, "bid":20000, "ad_type":188, "bid_type": 3, "trans_type": 1,
                    "user_id":1381757, "plan_id": 123, "unit_id": 1142,
                    "winfo_id": 1143, "match_type": 14, "mining_type": 116,
                    "ocpc_level":2, "ocpc_bid":18000, "roi_q_value":100000,
                    "inheritor_state": 2, "unit_ids_inherited_from": [2, 1002, 3002],
                    "general_trans_info": {"inherit_status": 1, "attribute_list": 1, "lift_budget_id": 111,
                    "lift_budget": 1000, "lift_start_time": 1682910000},
                    "mining_type_trigger_list":[116, 109, 0, 38], 
                    "adv_consume_t_list":[{"budget_id":0, "plan_consume": 280}]},
                    
            {"idea_id":2, "bid":2000, "ad_type":188, "bid_type": 3, "trans_type": 1,
                    "user_id":111, "plan_id": 234, "unit_id": 2,
                    "winfo_id": 1143, "match_type": 14, "mining_type": 116,
                    "ocpc_level":2, "ocpc_bid":1800, "roi_q_value":100000,
                    "general_trans_info":{"is_being_inherited": True, "attribute_list": 1, "lift_budget_id": 111,
                    "lift_budget": 1000, "lift_start_time": 1682899920},
                    "mining_type_trigger_list":[116, 109, 0, 38], 
                    "adv_consume_t_list":[{"budget_id":0, "plan_consume": 280}]},
                    
            {"idea_id":3, "bid":2000, "ad_type":188, "bid_type": 3, "trans_type": 1,
                    "user_id":3, "plan_id": 3, "unit_id": 3,
                    "winfo_id": 1143, "match_type": 14, "mining_type": 116,
                    "ocpc_level":2, "ocpc_bid":1800, "roi_q_value":100000,
                    "general_trans_info":{"attribute_list": 1, "lift_budget_id": 111,
                    "lift_budget": 1000, "lift_start_time": 1682899920},
                    "mining_type_trigger_list":[116, 109, 0, 38], 
                    "adv_consume_t_list":[{"budget_id":0, "plan_consume": 280}]},
                    
            {"idea_id":4, "bid":2000, "ad_type":188, "bid_type": 3, "trans_type": 1,
                    "user_id":4, "plan_id": 4, "unit_id": 4,
                    "winfo_id": 1143, "match_type": 14, "mining_type": 116,
                    "ocpc_level":2, "ocpc_bid":1800, "roi_q_value":100000,
                    "general_trans_info":{"attribute_list": 1, "lift_budget_id": 111,
                    "lift_budget": 1000, "lift_start_time": 1682899920},
                    "mining_type_trigger_list":[116, 109, 0, 38], 
                    "adv_consume_t_list":[{"budget_id":0, "plan_consume": 280}]},
                    
            {"idea_id":5, "bid":2000, "ad_type":188, "bid_type": 3, "trans_type": 1,
                    "user_id":5, "plan_id": 5, "unit_id": 5,
                    "winfo_id": 1143, "match_type": 14, "mining_type": 116,
                    "ocpc_level":2, "ocpc_bid":1800, "roi_q_value":100000,
                    "general_trans_info":{"attribute_list": 1, "lift_budget_id": 111,
                    "lift_budget": 1000, "lift_start_time": 1682899920},
                    "mining_type_trigger_list":[116, 109, 0, 38], 
                    "adv_consume_t_list":[{"budget_id":0, "plan_consume": 280}]}
                    ]
            
            self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_one_click_inherit", "0")
            self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_one_click_inherit_only_q", "1")
            self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_one_click_inherit_asp_parent_unitid", "1")
            self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_one_click_inherit_do_not_inherit_for_exp", "1")

            self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=43].stra_desc[name=smart_bid]." + \
                "plugin_desc[plugin_name=bind_adv_and_inherit_only_q].alive", 1)
           # idea_ctrq_dict = idea_ctrq()
           # idea_ctrq_dict.append(**{"idea_id":234, "ctrq":35000})
           # idea_ctrq_dict.append(**{"idea_id":114, "ctrq":30000})
           # idea_ctrq_dict.append(**{"idea_id":1, "ctrq":1000000})
           # idea_ctrq_dict.append(**{"idea_id":2, "ctrq":990000})
           # idea_ctrq_dict.append(**{"idea_id":4, "ctrq":20000})
           # self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)

            feedbsdata.setAd(len(update), update)
            self.t.feedproxystub.setFPData(feedbsdata)

            ratio_dict = OneClickLiftTuUseridSupportRatioDict()
            ratio_dict.append(**{"tu":"123", "cmatch":794, "userid":123, "ratio":0.9})
            ratio_dict.append(**{"tu":"*", "cmatch":700, "userid":111, "ratio":1.2})
            self.t.feedas.setReloadFile(OneClickLiftTuUseridSupportRatioDict, ratio_dict)


            inherit_dict = OneClickInheritPlanMaxConsumeDict()
            inherit_dict.append(**{"dim":1, "adid":0, "trans_type":"*", "p_conv":20,
                 "p_deep_conv":4, "max_comsume":100000})
            self.t.feedas.setReloadFile(OneClickInheritPlanMaxConsumeDict, inherit_dict)

            inherit_ctrq_black_dict = OneClickInheritCtrqBlackDict()
            inherit_ctrq_black_dict.append(**{"dim":1, "id":672, "is_black":1})
            inherit_ctrq_black_dict.append(**{"dim":1, "id":700, "is_black":1})
            self.t.feedas.setReloadFile(OneClickInheritCtrqBlackDict, inherit_ctrq_black_dict)

            hyper_dict = OneClickLiftPidHyperparameterDict()
            hyper_dict.append(**{"id":0, "kp":1.0, "ki":0.1, "kd":0.01})
            self.t.feedas.setReloadFile(OneClickLiftPidHyperparameterDict, hyper_dict)

            distribution_dict = OneClickLiftChargeDistributionDict()
            for hour in range(24):
                for min in range(12):
                    distribution_dict.append(**{"hour":hour, "minute":min * 5, "entity_id":0, "charge":2000})
            self.t.feedas.setReloadFile(OneClickLiftChargeDistributionDict, distribution_dict)

            self.t.feedas.setGflag("enable_one_click_lift", "yes")
            self.t.feedas.setGflag("bda_test", "yes")

            # 1682654400 2023-04-28 12:00:00
            redisdata = FeedAsRedisStubData(self.mp.m.env_num)

            #redis_value.appendf("%llu_%f_%f_%f", now_time, adv->one_click_lift_pid_ratio, current_gap, last_gap);
            #redis_key.appendf("%s_%llu_%llu", ONE_CLICK_LIFT_CACHE_PREFIX, adv->plan_id, adv->lift_start_time);
            key_1 = "lift_123_1682910000"
            # 1682913360:2023-05-01 11:56:00
            update_1 = "1682913360_0.15_0.1_0.2"
            redisdata.setOneClickLiftData(key_1, update_1)
            key_2 = "lift_234_1682910000"
            #1682913240 2023-05-01 11:54:00
            update_2 = "1682913240_0.15_0.1_0.2"
            redisdata.setOneClickLiftData(key_2, update_2)



            #### ctrq
            idea_ctrq_dict = idea_ctrq()
            idea_ctrq_dict.append(**{"idea_id":1, "ctrq":1000000})
            idea_ctrq_dict.append(**{"idea_id":2, "ctrq":110000})
            idea_ctrq_dict.append(**{"idea_id":3, "ctrq":102000})
            idea_ctrq_dict.append(**{"idea_id":4, "ctrq":100100})
            idea_ctrq_dict.append(**{"idea_id":5, "ctrq":200000})
            self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)


            #### roiq
            results = [\
            {"instance_error_no": 0, "instance_results":\
            [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.039, "pv": 1, "is_pv_conf": False}]},
            {"instance_error_no": 0, "instance_results":\
            [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.04, "pv": 1, "is_pv_conf": False}]},
            {"instance_error_no": 0, "instance_results":\
            [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.02, "pv": 1, "is_pv_conf": False}]},
            {"instance_error_no": 0, "instance_results":\
            [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.02, "pv": 1, "is_pv_conf": False}]},
            {"instance_error_no": 0, "instance_results":\
            [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.02, "pv": 1, "is_pv_conf": False}]}]
            self.t.new_predictor_stub.setFeedBesRoiqData(results)

            #dnnbesq
            results = [{"instance_error_no": 0, "instance_results": [
                    {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.244, "pv": 1, "is_pv_conf": False}]},
                    {"instance_error_no": 0, "instance_results": [
                    {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.244, "pv": 1, "is_pv_conf": False}]},
                    {"instance_error_no": 0, "instance_results": [
                    {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.244, "pv": 1, "is_pv_conf": False}]},
                    {"instance_error_no": 0, "instance_results": [
                    {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.244, "pv": 1, "is_pv_conf": False}]},
                    {"instance_error_no": 0, "instance_results": [
                    {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.244, "pv": 1, "is_pv_conf": False}]}]
            self.t.new_predictor_stub.setFeeddnnbesqData(results)

            self.t.feedas.restart()
            self.t.tester.sendReq()
            exp_str_list = [
                "one_click_inherit set child_adv[1142] unit_id to parent_adv[2] inherit_unitid_child",
                "one_click_inherit set child_adv[1142] final_unit_id_inherited_from to parent_adv->unit_id[2]",
                "one_click_inherit open enable_one_click_inherit_do_not_inherit_for_exp",
                "one_click_inherit im_ad_print set is_being_inherited[1] is_satisfy_q_inheritance_condition",
                "one_click_inherit adv unit_id[2] im_ad_print set inherit_unitid_child[1142]"
            ]
            for exp in exp_str_list:
                AssertTrue(self.t.checker.checkWfLogfromStr(exp))


        def test_add_boost_type(self):
            """
            This module provides a class and a function related to testing addition of boost types.
            """
            feedbsdata = FeedAsFeedProxyStubData()
            # 1682902800 ??2023-05-01 09:00:00
            # 1682899920 ?? 2023-05-01 08:12:00
            update = [\
            {"idea_id":1, "bid":20000, "ad_type":188, "bid_type": 3, "trans_type": 1,
                    "user_id":1381757, "plan_id": 123, "unit_id": 1142,
                    "winfo_id": 1143, "match_type": 14, "mining_type": 116,
                    "ocpc_level":2, "ocpc_bid":18000, "roi_q_value":100000,
                    "inheritor_state": 2, "unit_ids_inherited_from": [2, 1002, 3002],
                    "general_trans_info": {"inherit_status": 1, "attribute_list": 1, "lift_budget_id": 111,
                    "lift_budget": 1000, "lift_start_time": 1682910000},
                    "mining_type_trigger_list":[116, 109, 0, 38], 
                    "adv_consume_t_list":[{"budget_id":0, "plan_consume": 280}]},
                    
            {"idea_id":2, "bid":2000, "ad_type":188, "bid_type": 3, "trans_type": 1,
                    "user_id":111, "plan_id": 234, "unit_id": 2,
                    "winfo_id": 1143, "match_type": 14, "mining_type": 116,
                    "ocpc_level":2, "ocpc_bid":1800, "roi_q_value":100000,
                    "general_trans_info":{"is_being_inherited": True, "attribute_list": 1, "lift_budget_id": 111,
                    "lift_budget": 1000, "lift_start_time": 1682899920},
                    "mining_type_trigger_list":[116, 109, 0, 38], 
                    "adv_consume_t_list":[{"budget_id":0, "plan_consume": 280}]},
                    
            {"idea_id":3, "bid":2000, "ad_type":188, "bid_type": 3, "trans_type": 1,
                    "user_id":3, "plan_id": 3, "unit_id": 3,
                    "winfo_id": 1143, "match_type": 14, "mining_type": 116,
                    "ocpc_level":2, "ocpc_bid":1800, "roi_q_value":100000,
                    "general_trans_info":{"attribute_list": 1, "lift_budget_id": 111,
                    "lift_budget": 1000, "lift_start_time": 1682899920},
                    "mining_type_trigger_list":[116, 109, 0, 38], 
                    "adv_consume_t_list":[{"budget_id":0, "plan_consume": 280}]},
                    
            {"idea_id":4, "bid":2000, "ad_type":188, "bid_type": 3, "trans_type": 1,
                    "user_id":4, "plan_id": 4, "unit_id": 4,
                    "winfo_id": 1143, "match_type": 14, "mining_type": 116,
                    "ocpc_level":2, "ocpc_bid":1800, "roi_q_value":100000,
                    "general_trans_info":{"attribute_list": 1, "lift_budget_id": 111,
                    "lift_budget": 1000, "lift_start_time": 1682899920},
                    "mining_type_trigger_list":[116, 109, 0, 38], 
                    "adv_consume_t_list":[{"budget_id":0, "plan_consume": 280}]},
                    
            {"idea_id":5, "bid":2000, "ad_type":188, "bid_type": 3, "trans_type": 1,
                    "user_id":5, "plan_id": 5, "unit_id": 5,
                    "winfo_id": 1143, "match_type": 14, "mining_type": 116,
                    "ocpc_level":2, "ocpc_bid":1800, "roi_q_value":100000,
                    "general_trans_info":{"attribute_list": 1, "lift_budget_id": 111,
                    "lift_budget": 1000, "lift_start_time": 1682899920},
                    "mining_type_trigger_list":[116, 109, 0, 38], 
                    "adv_consume_t_list":[{"budget_id":0, "plan_consume": 280}]}
                    ]
            
            self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_one_click_inherit", "0")
            self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_one_click_inherit_only_q", "1")
            self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_one_click_inherit_asp_parent_unitid", "1")
            self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_one_click_inherit_do_not_inherit_for_exp", "1")
            self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_one_click_inherit_add_boost_type", "1")
            self.t.feedas.ModifyConfByCfmod("switches", 
                "DYNC_enable_one_click_inherit_parent_can_be_inherited_whose_boost_type_valid", "1")

            self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=43].stra_desc[name=smart_bid]." + \
                "plugin_desc[plugin_name=bind_adv_and_inherit_only_q].alive", 1)
           # idea_ctrq_dict = idea_ctrq()
           # idea_ctrq_dict.append(**{"idea_id":234, "ctrq":35000})
           # idea_ctrq_dict.append(**{"idea_id":114, "ctrq":30000})
           # idea_ctrq_dict.append(**{"idea_id":1, "ctrq":1000000})
           # idea_ctrq_dict.append(**{"idea_id":2, "ctrq":990000})
           # idea_ctrq_dict.append(**{"idea_id":4, "ctrq":20000})
           # self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)

            feedbsdata.setAd(len(update), update)
            self.t.feedproxystub.setFPData(feedbsdata)

            ratio_dict = OneClickLiftTuUseridSupportRatioDict()
            ratio_dict.append(**{"tu":"123", "cmatch":794, "userid":123, "ratio":0.9})
            ratio_dict.append(**{"tu":"*", "cmatch":700, "userid":111, "ratio":1.2})
            self.t.feedas.setReloadFile(OneClickLiftTuUseridSupportRatioDict, ratio_dict)


            inherit_dict = OneClickInheritPlanMaxConsumeDict()
            inherit_dict.append(**{"dim":1, "adid":0, "trans_type":"*", "p_conv":20,
                 "p_deep_conv":4, "max_comsume":100000})
            self.t.feedas.setReloadFile(OneClickInheritPlanMaxConsumeDict, inherit_dict)

            inherit_ctrq_black_dict = OneClickInheritCtrqBlackDict()
            inherit_ctrq_black_dict.append(**{"dim":1, "id":672, "is_black":1})
            inherit_ctrq_black_dict.append(**{"dim":1, "id":700, "is_black":1})
            self.t.feedas.setReloadFile(OneClickInheritCtrqBlackDict, inherit_ctrq_black_dict)

            hyper_dict = OneClickLiftPidHyperparameterDict()
            hyper_dict.append(**{"id":0, "kp":1.0, "ki":0.1, "kd":0.01})
            self.t.feedas.setReloadFile(OneClickLiftPidHyperparameterDict, hyper_dict)

            distribution_dict = OneClickLiftChargeDistributionDict()
            for hour in range(24):
                for min in range(12):
                    distribution_dict.append(**{"hour":hour, "minute":min * 5, "entity_id":0, "charge":2000})
            self.t.feedas.setReloadFile(OneClickLiftChargeDistributionDict, distribution_dict)

            self.t.feedas.setGflag("enable_one_click_lift", "yes")
            self.t.feedas.setGflag("bda_test", "yes")

            # 1682654400 2023-04-28 12:00:00
            redisdata = FeedAsRedisStubData(self.mp.m.env_num)

            #redis_value.appendf("%llu_%f_%f_%f", now_time, adv->one_click_lift_pid_ratio, current_gap, last_gap);
            #redis_key.appendf("%s_%llu_%llu", ONE_CLICK_LIFT_CACHE_PREFIX, adv->plan_id, adv->lift_start_time);
            key_1 = "lift_123_1682910000"
            # 1682913360:2023-05-01 11:56:00
            update_1 = "1682913360_0.15_0.1_0.2"
            redisdata.setOneClickLiftData(key_1, update_1)
            key_2 = "lift_234_1682910000"
            #1682913240 2023-05-01 11:54:00
            update_2 = "1682913240_0.15_0.1_0.2"
            redisdata.setOneClickLiftData(key_2, update_2)



            #### ctrq
            idea_ctrq_dict = idea_ctrq()
            idea_ctrq_dict.append(**{"idea_id":1, "ctrq":1000000})
            idea_ctrq_dict.append(**{"idea_id":2, "ctrq":110000})
            idea_ctrq_dict.append(**{"idea_id":3, "ctrq":102000})
            idea_ctrq_dict.append(**{"idea_id":4, "ctrq":100100})
            idea_ctrq_dict.append(**{"idea_id":5, "ctrq":200000})
            self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)


            #### roiq
            results = [\
            {"instance_error_no": 0, "instance_results":\
            [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.039, "pv": 1, "is_pv_conf": False}]},
            {"instance_error_no": 0, "instance_results":\
            [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.04, "pv": 1, "is_pv_conf": False}]},
            {"instance_error_no": 0, "instance_results":\
            [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.02, "pv": 1, "is_pv_conf": False}]},
            {"instance_error_no": 0, "instance_results":\
            [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.02, "pv": 1, "is_pv_conf": False}]},
            {"instance_error_no": 0, "instance_results":\
            [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.02, "pv": 1, "is_pv_conf": False}]}]
            self.t.new_predictor_stub.setFeedBesRoiqData(results)

            #dnnbesq
            results = [{"instance_error_no": 0, "instance_results": [
                    {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.244, "pv": 1, "is_pv_conf": False}]},
                    {"instance_error_no": 0, "instance_results": [
                    {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.244, "pv": 1, "is_pv_conf": False}]},
                    {"instance_error_no": 0, "instance_results": [
                    {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.244, "pv": 1, "is_pv_conf": False}]},
                    {"instance_error_no": 0, "instance_results": [
                    {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.244, "pv": 1, "is_pv_conf": False}]},
                    {"instance_error_no": 0, "instance_results": [
                    {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.244, "pv": 1, "is_pv_conf": False}]}]
            self.t.new_predictor_stub.setFeeddnnbesqData(results)

            self.t.feedas.restart()
            self.t.tester.sendReq()
            exp_str_list = [
                "one_click_inherit boost_type was bes_support_type_new[0] bes_boost_type[0]" \
                        " is_bes_boost_adv[0] before update",
                "one_click_inherit boost_type was bes_support_type_new[2048] " \
                        "bes_boost_type[2048] is_bes_boost_adv[1] after update",
                "one_click_inherit boost_type verification success, child ideaid[1] parent ideaid[2]"
            ]
            for exp in exp_str_list:
                AssertTrue(self.t.checker.checkWfLogfromStr(exp))

        def test_coe(self):
            """
            test_2
            now_time: 1682913600 2023-05-01 12:00:00 
            """
            feedbsdata = FeedAsFeedProxyStubData()
            # 1682902800 ??2023-05-01 09:00:00
            # 1682899920 ?? 2023-05-01 08:12:00
            update = [\
            {"idea_id":1, "bid":20000, "ad_type":188, "bid_type": 3, "trans_type": 1,
                    "user_id":1381757, "plan_id": 123, "unit_id": 1142,
                    "winfo_id": 1143, "match_type": 14, "mining_type": 116,
                    "ocpc_level":2, "ocpc_bid":18000, "roi_q_value":100000,
                    "inheritor_state": 2, "unit_ids_inherited_from": [2, 1002, 3002],
                    "general_trans_info": {"inherit_status": 1, "attribute_list": 1, "lift_budget_id": 111,
                    "lift_budget": 1000, "lift_start_time": 1682910000},
                    "mining_type_trigger_list":[116, 109, 0, 38], 
                    "adv_consume_t_list":[{"budget_id":0, "plan_consume": 280}]},
                    
            {"idea_id":2, "bid":2000, "ad_type":188, "bid_type": 3, "trans_type": 1,
                    "user_id":111, "plan_id": 234, "unit_id": 2,
                    "winfo_id": 1143, "match_type": 14, "mining_type": 116,
                    "ocpc_level":2, "ocpc_bid":1800, "roi_q_value":100000,
                    "general_trans_info":{"is_being_inherited": True, "attribute_list": 1, "lift_budget_id": 111,
                    "lift_budget": 1000, "lift_start_time": 1682899920},
                    "mining_type_trigger_list":[116, 109, 0, 38], 
                    "adv_consume_t_list":[{"budget_id":0, "plan_consume": 280}]},
                    
            {"idea_id":3, "bid":2000, "ad_type":188, "bid_type": 3, "trans_type": 1,
                    "user_id":3, "plan_id": 3, "unit_id": 3,
                    "winfo_id": 1143, "match_type": 14, "mining_type": 116,
                    "ocpc_level":2, "ocpc_bid":1800, "roi_q_value":100000,
                    "general_trans_info":{"attribute_list": 1, "lift_budget_id": 111,
                    "lift_budget": 1000, "lift_start_time": 1682899920},
                    "mining_type_trigger_list":[116, 109, 0, 38], 
                    "adv_consume_t_list":[{"budget_id":0, "plan_consume": 280}]},
                    
            {"idea_id":4, "bid":2000, "ad_type":188, "bid_type": 3, "trans_type": 1,
                    "user_id":4, "plan_id": 4, "unit_id": 4,
                    "winfo_id": 1143, "match_type": 14, "mining_type": 116,
                    "ocpc_level":2, "ocpc_bid":1800, "roi_q_value":100000,
                    "general_trans_info":{"attribute_list": 1, "lift_budget_id": 111,
                    "lift_budget": 1000, "lift_start_time": 1682899920},
                    "mining_type_trigger_list":[116, 109, 0, 38], 
                    "adv_consume_t_list":[{"budget_id":0, "plan_consume": 280}]},
                    
            {"idea_id":5, "bid":2000, "ad_type":188, "bid_type": 3, "trans_type": 1,
                    "user_id":5, "plan_id": 5, "unit_id": 5,
                    "winfo_id": 1143, "match_type": 14, "mining_type": 116,
                    "ocpc_level":2, "ocpc_bid":1800, "roi_q_value":100000,
                    "general_trans_info":{"attribute_list": 1, "lift_budget_id": 111,
                    "lift_budget": 1000, "lift_start_time": 1682899920},
                    "mining_type_trigger_list":[116, 109, 0, 38], 
                    "adv_consume_t_list":[{"budget_id":0, "plan_consume": 280}]}
                    ]
            
            self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_one_click_inherit", "0")
            self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_one_click_inherit_only_q", "1")
            self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_one_click_inherit_asp_parent_unitid", "1")
            self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_one_click_inherit_coe", "1")

            self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=43].stra_desc[name=smart_bid]." + \
                "plugin_desc[plugin_name=bind_adv_and_inherit_only_q].alive", 1)
           # idea_ctrq_dict = idea_ctrq()
           # idea_ctrq_dict.append(**{"idea_id":234, "ctrq":35000})
           # idea_ctrq_dict.append(**{"idea_id":114, "ctrq":30000})
           # idea_ctrq_dict.append(**{"idea_id":1, "ctrq":1000000})
           # idea_ctrq_dict.append(**{"idea_id":2, "ctrq":990000})
           # idea_ctrq_dict.append(**{"idea_id":4, "ctrq":20000})
           # self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)

            feedbsdata.setAd(len(update), update)
            self.t.feedproxystub.setFPData(feedbsdata)

            ratio_dict = OneClickLiftTuUseridSupportRatioDict()
            ratio_dict.append(**{"tu":"123", "cmatch":794, "userid":123, "ratio":0.9})
            ratio_dict.append(**{"tu":"*", "cmatch":700, "userid":111, "ratio":1.2})
            self.t.feedas.setReloadFile(OneClickLiftTuUseridSupportRatioDict, ratio_dict)


            inherit_dict = OneClickInheritPlanMaxConsumeDict()
            inherit_dict.append(**{"dim":1, "adid":0, "trans_type":"*", "p_conv":20,
                 "p_deep_conv":4, "max_comsume":100000})
            self.t.feedas.setReloadFile(OneClickInheritPlanMaxConsumeDict, inherit_dict)

            inherit_ctrq_black_dict = OneClickInheritCtrqBlackDict()
            inherit_ctrq_black_dict.append(**{"dim":1, "id":672, "is_black":1})
            inherit_ctrq_black_dict.append(**{"dim":1, "id":700, "is_black":1})
            self.t.feedas.setReloadFile(OneClickInheritCtrqBlackDict, inherit_ctrq_black_dict)

            inherit_coe_whitelist = OneClickInheritCoeWhiteList()
            inherit_coe_whitelist.append(**{"userid":1381757, "planid":123, "unitid":1142})
            inherit_coe_whitelist.append(**{"userid":111, "planid":234, "unitid":2})
            self.t.feedas.setReloadFile(OneClickInheritCoeWhiteList, inherit_coe_whitelist)

            hyper_dict = OneClickLiftPidHyperparameterDict()
            hyper_dict.append(**{"id":0, "kp":1.0, "ki":0.1, "kd":0.01})
            self.t.feedas.setReloadFile(OneClickLiftPidHyperparameterDict, hyper_dict)

            distribution_dict = OneClickLiftChargeDistributionDict()
            for hour in range(24):
                for min in range(12):
                    distribution_dict.append(**{"hour":hour, "minute":min * 5, "entity_id":0, "charge":2000})
            self.t.feedas.setReloadFile(OneClickLiftChargeDistributionDict, distribution_dict)

            self.t.feedas.setGflag("enable_one_click_lift", "yes")
            self.t.feedas.setGflag("bda_test", "yes")
            self.t.feedas.setGflag("show_control_exp", "yes")

            # 1682654400 2023-04-28 12:00:00
            redisdata = FeedAsRedisStubData(self.mp.m.env_num)

            #redis_value.appendf("%llu_%f_%f_%f", now_time, adv->one_click_lift_pid_ratio, current_gap, last_gap);
            #redis_key.appendf("%s_%llu_%llu", ONE_CLICK_LIFT_CACHE_PREFIX, adv->plan_id, adv->lift_start_time);
            key_1 = "lift_123_1682910000"
            # 1682913360:2023-05-01 11:56:00
            update_1 = "1682913360_0.15_0.1_0.2"
            redisdata.setOneClickLiftData(key_1, update_1)
            key_2 = "lift_234_1682910000"
            #1682913240 2023-05-01 11:54:00
            update_2 = "1682913240_0.15_0.1_0.2"
            redisdata.setOneClickLiftData(key_2, update_2)



            #### ctrq
            idea_ctrq_dict = idea_ctrq()
            idea_ctrq_dict.append(**{"idea_id":1, "ctrq":100000})
            idea_ctrq_dict.append(**{"idea_id":2, "ctrq":110000})
            idea_ctrq_dict.append(**{"idea_id":3, "ctrq":102000})
            idea_ctrq_dict.append(**{"idea_id":4, "ctrq":100100})
            idea_ctrq_dict.append(**{"idea_id":5, "ctrq":200000})
            self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)


            #### roiq
            results = [\
            {"instance_error_no": 0, "instance_results":\
            [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.039, "pv": 1, "is_pv_conf": False}]},
            {"instance_error_no": 0, "instance_results":\
            [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.04, "pv": 1, "is_pv_conf": False}]},
            {"instance_error_no": 0, "instance_results":\
            [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.02, "pv": 1, "is_pv_conf": False}]},
            {"instance_error_no": 0, "instance_results":\
            [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.02, "pv": 1, "is_pv_conf": False}]},
            {"instance_error_no": 0, "instance_results":\
            [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.02, "pv": 1, "is_pv_conf": False}]}]
            self.t.new_predictor_stub.setFeedBesRoiqData(results)

            #dnnbesq
            results = [{"instance_error_no": 0, "instance_results": [
                    {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.244, "pv": 1, "is_pv_conf": False}]},
                    {"instance_error_no": 0, "instance_results": [
                    {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.244, "pv": 1, "is_pv_conf": False}]},
                    {"instance_error_no": 0, "instance_results": [
                    {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.244, "pv": 1, "is_pv_conf": False}]},
                    {"instance_error_no": 0, "instance_results": [
                    {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.244, "pv": 1, "is_pv_conf": False}]},
                    {"instance_error_no": 0, "instance_results": [
                    {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.244, "pv": 1, "is_pv_conf": False}]}]
            self.t.new_predictor_stub.setFeeddnnbesqData(results)

            self.t.feedas.restart()
            self.t.tester.sendReq()
            exp_str_list = [
                "one_click_inherit coe select_adv_with_max_q: userid[111] planid[234] unitid[2] parent_Q[4400000000.000000] "\
                        "reach_adjust_coe[1.000000] child_Q[3900000000.000000] child_reach_adjust_coe[1.000000]",
                "one_click_inherit select_adv_with_max_q: New max Q found, unit_id[2] q[4400000000.000000] ctrq[110000.000000]"\
                        "roiq[40000.000000] deeproiq[0.000000] reach_adjust_coe[1.000000] ocpc_deep_ad_coef[1.000000]",
                "one_click_inherit set child_adv[1142] final_unit_id_inherited_from to parent_adv->unit_id[2]",
                "one_click_inherit adjust child reach_adjust_coe: "\
                        "parent_reach_adjust_coe[1.000000], child_reach_adjust_coe[1.000000] child_final_unit_id_inherited_from[1000000000000002]"
            ]
            for exp in exp_str_list:
                AssertTrue(self.t.checker.checkWfLogfromStr(exp))
