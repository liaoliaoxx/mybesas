#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: zhijun
@copyright: Baidu Inc
@date: 2022.11.25
"""
from lib.feedasmodule.feedas_import import *
from lib.feedasmodule.feedas_xboxstub import FeedAsXboxStubData
from lib.feedasmodule.feedas_feedproxystub import FeedAsFeedProxyStubData
import time
import random

class TestXboxCenterModule(FeedAsCase):
    """
    XboxCenter module
    """
    OWNER = "zhijun"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """公用配置等可在这里写"""
        self.t.feedas.setGflag("enable_feed_user_xbox_center", "yes")
        self.t.feedas.setGflag("enable_feeduserq")
        self.t.feedas.setGflag("use_user_embedding")
        self.t.feedas.setGflag("bda_test")
        confdict = {
                 "DYNC_ums_srcids":"1",
                 "DYNC_add_user_xbox_center": "1",
                 "DYNC_enable_user_understand_signal_xbox":"1",
                 "DYNC_enable_new_device_to_adplus":"1",
                 "DYNC_enable_new_device_revise_with_gtapplist":"1",
                 "DYNC_enable_new_device_revise_with_query":"1",
                 "DYNC_add_adplus_trans_info":"1",
                 "DYNC_enable_besannq": "1",
                 "DYNC_add_bes_related_field": "1",

                "DYNC_url_willcard_original_oaid": 1,
                "DYNC_url_wildcard_oaid": 1,
                "DYNC_enable_uas": 1,
                "DYNC_uas_bes_oaid": 1,
                "DYNC_enable_wangzhuan_feature": 1,
                "DYNC_enable_feedbesroihq": "1",
                "DYNC_enable_bes_device_id_info": 1,
                "DYNC_enable_clique_graph_use_new_devid": 1,
                "DYNC_enable_clique_graph_use_similar_users": 1,
                "DYNC_enable_device_id_ori_type": 1,
                "DYNC_enable_clique_graph_queryq": 1,

                "DYNC_enable_bes_assistq_simulation":"1",
                "DYNC_simulation_pblog":"1",
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("src_info", \
                "src_infos[src_id=1288].product_type", \
                "5")
        self.t.feedas.ModifyConfByCfmod("global_params", "user_understand_signal_xbox_srcids", "1288,1301,1501")
        self.t.feedas.ModifyConfByCfmod("global_params", "user_understand_signal_xbox_tag", "")
        self.t.feedas.ModifyConfByCfmod("global_params", "user_understand_signal_xbox_key_list", 
            "{imei},{imei_md5},{oaid},{oaid_md5},{mob_cuid},{idfa},{idfa_md5},{cuid},{caid},{caid_md5}")
        self.t.feedas.ModifyConfByCfmod("global_params", "new_device_signal_max_interval_days", 7)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
            "new_predict_phases[phase_name=user_embedding_phase].models[model_name=besannq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
            "new_predict_phases[phase_name=user_embedding_phase].models[model_name=besscvrannq].enabled", 1) 
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_gst_predictor", 1)
        self.t.tester.setQuery('cgquery')

        self.xboxDataList = []
        for xid in range(0, 20):
            random.seed(xid)
            xboxData = {
                "status":"0",
                "result_status":"0",
                "result": {"first_pv_date": 19321,
                            "last_pv_date": 19322, 
                            "wangzhuan_statistics": [{"app_inst_num":6, "app_act_num_in30days":2, 
                                    "app_act_hours_in30days_from_media_req":5, 
                                    "app_act_minutes_in30days_from_media_req":30}], 
                            "hierarchy_trigger_signals": [{"signal_type":"app_it", "signals":["game", "edu"]},
                                    {"signal_type":"appsize", "signals":["60", "10"]}]
                        }
            }
            self.xboxDataList.append(xboxData)
        # print [(idx, xboxData["result"]["user_vector"][0]) for idx, xboxData in enumerate(self.xboxDataList)]

    def testCliqueGraphUservec_IOS_Miss(self):
        """测试testCliqueGraphUservec_IOS_Miss"""
        self.t.feedas.ModifyConfByCfmod("global_params", "user_understand_signal_xbox_tag", "")

        confdict = {
            "src_num": 1,
            "src_id_0": 1288,
            "req_num_0": 3,
            "flow_type": 1,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "bes_device_id_list":
                '[{"id":"409B37FD-0000-AAAA-CCCC-FD42CFAADF72", "type":1, "crypto":1, "source":1, "ori_type":5},' # device_id
                '{"id":"409B37FD-0000-AAAA-CCCC-FD42CFAADF72", "type":5, "crypto":1, "source":2},' # idfa
                '{"id":"409B37FD-3F49-4A7B-AA00-AABBCC00DDEE", "type":6, "crypto":1, "source":2},'  # caid
                '{"id":"A377367517B4C7570DE8A5B1EB191DD2", "type":7, "crypto":1, "source":1}]',  # cuid
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"dc_cuid\",\"value\":\"cuid_123\"},"
                "{\"key\":\"os_id\",\"value\":\"1\"},"
                "{\"key\":\"wosid\",\"value\":\"2\"},"
                "{\"key\":\"device_id\",\"value\":\"idfa_123\"},"
                "{\"key\":\"imei_md5\",\"value\":\"imei_md5_123\"},"
                "{\"key\":\"oaid_v\",\"value\":\"oaid_123\"},"
                "{\"key\":\"forum_id\",\"value\":\"3243258759843\"},"
                "{\"key\":\"forum_name\",\"value\":\"test1\"},"
                "{\"key\":\"forum_dir\",\"value\":\"test2\"},"
                "{\"key\":\"forum_second_dir\",\"value\":\"test21\"},"
                "{\"key\":\"page_name\", \"value\":\"FRS\"},"
                "{\"key\":\"thread_title\",\"value\":\"test4\"},"
                "{\"key\":\"forum_idfa\",\"value\":\"test5\"},"
                "{\"key\":\"passport_user_id_ums\",\"value\":\"987654321\"},"
                "{\"key\":\"dev_tp\",\"value\":\"test_bes_brand\"},"
                "{\"key\":\"tu\", \"value\":\"test_tu\"},"
                "{\"key\":\"fenrun_1288\",\"value_list\":["
                    "{\"key\":\"wi\", \"value\":\"1251_wi\"}," \
                    "{\"key\":\"fn\", \"value\":\"1251_fn\"}," \
                    "{\"key\":\"ctk\", \"value\":\"1251_ctk\"}," \
                    "{\"key\":\"tu\", \"value\":\"6141075\"}," \
                    "{\"key\":\"tm\", \"value\":\"1251_tm\"}," \
                    "{\"key\":\"acid\", \"value\":\"1251_acid\"}," \
                    "{\"key\":\"sdk_v\", \"value\":\"1251_sdkv\"}," \
                    "{\"key\":\"ssp\", \"value\":\"1251_ssp\"}," \
                    "{\"key\":\"td\", \"value\":\"1251_td\"}," \
                    "{\"key\":\"ch\", \"value\":\"1251_ch\"}," \
                    "{\"key\":\"nttp\", \"value\":\"1251_nttp\"}," \
                    "{\"key\":\"app_sid\", \"value\":\"1251_appsid\"}"
                    "]}"
            "]}",
            "req_print":"wuid:wiaui_1309841333_7833;wosid:1;wosver:windows;wbwsid:800;"\
                    "wpt:2;cuid:cuid_A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        mapperdata = FeedAsXboxStubData()
        xboxInfo = []
        for xid in range(0, 5):
            xboxData = {
                "status":"0",
                "result_status":"1",
                "result": {}
            }
            xboxInfo.append(xboxData)
        mapperdata.setUserUnderstandSignal_MapperData(len(xboxInfo), xboxInfo)
        self.t.xboxstub.setMapper(mapperdata)
        self.t.feedas.restart()
        self.t.tester.sendReq()

        # 注册xbox请求
        exp_str = "user_xbox_center, register_request table_name:bes_new_device"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # 填写key
        exp_str = "UserUnderstandSignalParllelRequest key idfa_md5 is : bf04834c21a99431ec2bf17a204a8165."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "UserUnderstandSignalParllelRequest key idfa is : 409B37FD-0000-AAAA-CCCC-FD42CFAADF72."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "UserUnderstandSignalParllelRequest key caid_md5 is : 0d27bdbbb283f4f545d89ff260ff1f78."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "UserUnderstandSignalParllelRequest key caid is : 409B37FD-3F49-4A7B-AA00-AABBCC00DDEE."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "UserUnderstandSignalParllelRequest key cuid is : A377367517B4C7570DE8A5B1EB191DD2."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # # 解析xbox返回结果
        exp_str = "UserUnderstandSignalParllelRequest query extract xbox result not_found."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "UserUnderstandSignalParllelRequest set new_device"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "UserUnderstandSignalParllelRequest get device_first_pv_date[0], " \
          "device_first_pv_interval_days[0], device_last_pv_date[0], device_last_pv_interval_days[0]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "UserUnderstandSignalParllelRequest get wangzhuan_statistics:{}"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # 下发给adplus
        exp_str = "new_device signal for adplus is [signal_type: \"new_device\" signals: \"0\"]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "hierarchy_trigger_signals for adplus is [signal_type: \"new_device\" signals: \"0\"; ]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # asp日志
        exp_str = "set first_pv_interval[0] to asplog."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        # simulation日志
        exp_str = "set device_first_pv_interval_days[0] into simulation"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testCliqueGraphUservec_IOS_Overtime(self):
        """测试testCliqueGraphUservec_IOS_Overtime"""
        self.t.feedas.ModifyConfByCfmod("global_params", "user_understand_signal_xbox_tag", "")

        confdict = {
            "src_num": 1,
            "src_id_0": 1288,
            "req_num_0": 3,
            "flow_type": 1,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "bes_device_id_list":
                '[{"id":"409B37FD-0000-AAAA-CCCC-FD42CFAADF72", "type":1, "crypto":1, "source":1, "ori_type":5},' # device_id
                '{"id":"409B37FD-0000-AAAA-CCCC-FD42CFAADF72", "type":5, "crypto":1, "source":2},' # idfa
                '{"id":"409B37FD-3F49-4A7B-AA00-AABBCC00DDEE", "type":6, "crypto":1, "source":2},'  # caid
                '{"id":"A377367517B4C7570DE8A5B1EB191DD2", "type":7, "crypto":1, "source":1}]',  # cuid
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"dc_cuid\",\"value\":\"cuid_123\"},"
                "{\"key\":\"os_id\",\"value\":\"1\"},"
                "{\"key\":\"wosid\",\"value\":\"2\"},"
                "{\"key\":\"device_id\",\"value\":\"idfa_123\"},"
                "{\"key\":\"imei_md5\",\"value\":\"imei_md5_123\"},"
                "{\"key\":\"oaid_v\",\"value\":\"oaid_123\"},"
                "{\"key\":\"forum_id\",\"value\":\"3243258759843\"},"
                "{\"key\":\"forum_name\",\"value\":\"test1\"},"
                "{\"key\":\"forum_dir\",\"value\":\"test2\"},"
                "{\"key\":\"forum_second_dir\",\"value\":\"test21\"},"
                "{\"key\":\"page_name\", \"value\":\"FRS\"},"
                "{\"key\":\"thread_title\",\"value\":\"test4\"},"
                "{\"key\":\"forum_idfa\",\"value\":\"test5\"},"
                "{\"key\":\"passport_user_id_ums\",\"value\":\"987654321\"},"
                "{\"key\":\"dev_tp\",\"value\":\"test_bes_brand\"},"
                "{\"key\":\"tu\", \"value\":\"test_tu\"},"
                "{\"key\":\"fenrun_1288\",\"value_list\":["
                    "{\"key\":\"wi\", \"value\":\"1251_wi\"}," \
                    "{\"key\":\"fn\", \"value\":\"1251_fn\"}," \
                    "{\"key\":\"ctk\", \"value\":\"1251_ctk\"}," \
                    "{\"key\":\"tu\", \"value\":\"6141075\"}," \
                    "{\"key\":\"tm\", \"value\":\"1251_tm\"}," \
                    "{\"key\":\"acid\", \"value\":\"1251_acid\"}," \
                    "{\"key\":\"sdk_v\", \"value\":\"1251_sdkv\"}," \
                    "{\"key\":\"ssp\", \"value\":\"1251_ssp\"}," \
                    "{\"key\":\"td\", \"value\":\"1251_td\"}," \
                    "{\"key\":\"ch\", \"value\":\"1251_ch\"}," \
                    "{\"key\":\"nttp\", \"value\":\"1251_nttp\"}," \
                    "{\"key\":\"app_sid\", \"value\":\"1251_appsid\"}"
                    "]}"
            "]}",
            "req_print":"wuid:wiaui_1309841333_7833;wosid:1;wosver:windows;wbwsid:800;"\
                    "wpt:2;cuid:cuid_A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        mapperdata = FeedAsXboxStubData()
        xboxInfo = []
        for xid in range(0, 1):
            xboxData = {
                "status":"0",
                "result_status":"1",
                "result": {"error":1}
            }
            xboxInfo.append(xboxData)
        mapperdata.setUserUnderstandSignal_MapperData(len(xboxInfo), xboxInfo)
        self.t.xboxstub.setMapper(mapperdata)
        self.t.feedas.restart()
        self.t.tester.sendReq()

        # 注册xbox请求
        exp_str = "user_xbox_center, register_request table_name:bes_new_device"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # 填写key
        exp_str = "UserUnderstandSignalParllelRequest key idfa_md5 is : bf04834c21a99431ec2bf17a204a8165."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "UserUnderstandSignalParllelRequest key idfa is : 409B37FD-0000-AAAA-CCCC-FD42CFAADF72."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "UserUnderstandSignalParllelRequest key caid_md5 is : 0d27bdbbb283f4f545d89ff260ff1f78."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "UserUnderstandSignalParllelRequest key caid is : 409B37FD-3F49-4A7B-AA00-AABBCC00DDEE."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "UserUnderstandSignalParllelRequest key cuid is : A377367517B4C7570DE8A5B1EB191DD2."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # 解析xbox返回结果
        exp_str = "UserUnderstandSignalParllelRequest query extract xbox result failed."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "UserUnderstandSignalParllelRequest get device_first_pv_date[0], " \
          "device_first_pv_interval_days[-1], device_last_pv_date[0], device_last_pv_interval_days[-1]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "UserUnderstandSignalParllelRequest get wangzhuan_statistics:{}"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # 下发给adplus
        exp_str = "new_device signal for adplus is [signal_type: \"new_device\" signals: "
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "hierarchy_trigger_signals for adplus is []"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # asp日志
        exp_str = "set first_pv_interval\[\d\] to asplog."
        AssertFalse(self.t.checker.checkWfLogfromRe(exp_str))
        
        # simulation日志
        exp_str = "set device_first_pv_interval_days[-1] into simulation"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
