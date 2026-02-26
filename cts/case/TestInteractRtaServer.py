#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: keshuai
@copyright: Baidu Inc
@date: 2021-01-29
"""
from lib.feedasmodule.feedas_import import *

class TestInteractRtaServer(FeedAsCase):
    """
    rtaԤȡ
    """
    OWNER = "keshuai"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """common config"""
        switches = {
                "DYNC_enable_rtaserver": "1",
                "DYNC_enable_rta_ios_add_caid_aaid_bt_ut":"1"
                }
        self.t.feedas.setConfsValue("switches", **switches)

        self.t.feedas.ModifyConfByCfmod("global_params", "interact_rta_default_probability", "1")
        self.t.feedas.InsertConfByCfmod("global_params", "encourage_video_inside_srcids", "1251")

        self.general_trans_data = {
                "data_type": "feedas",
                "trans_info_list": [
                    {"key": "tu", "value": "1251_tu"},
                    {"key": "device_id_encrypt_type", "value": "0"},
                    {"key": "device_id", "value": "device_id_0"},
                    {"key": "os_version", "value": "12.2.1"},
                    {"key": "app_sid", "value": "app_sid_0"},
                    {"key": "iadex", "value": "2"}, ]}

        confdict = {
                "src_num": 1,
                "src_id_0": 1251,
                "req_num_0": 2,
                "passport": 987654321,
                "baidu_id": "9EE5CDEAA29D10B31F940C434A447B9D",
                "general_trans_data": json.dumps(self.general_trans_data),
                "shown_info": "",
                "req_print": "wosid:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        bes_prefetch_user_tokes = BesPrefetchUserTokensDict()
        bes_prefetch_user_tokes.append(**{"key": "bes_rta_prefetch", "tokens":"baidu_token,baidu_token1"})
        self.t.feedas.setReloadFile(BesPrefetchUserTokensDict, bes_prefetch_user_tokes)

        rta_prefetch_user = BesPrefetchUsersDict()
        rta_prefetch_user.append(**{"api_url": "www.baidu.com",
            "token": "baidu_token", "request_timeout": 100,
            "cache_time":  1, "rta_ids": [1001, 1002], "need_cuid": 1,
            "need_device_brand_id": 1, "need_os_major_version": 1,
            "rta_customer_token": "customer_token", "is_alipay_request": 0})
        self.t.feedas.setReloadFile(BesPrefetchUsersDict, rta_prefetch_user)

    def test_interact_rtaserver_with_ios(self):
        """ test interact_rtaserver normal case with ios"""
        confdict = {
                "src_num": 1,
                "src_id_0": 1251,
                "req_num_0": 2,
                "passport": 987654321,
                "baidu_id": "9EE5CDEAA29D10B31F940C434A447B9D",
                "general_trans_data": json.dumps(self.general_trans_data),
                "shown_info": "",
                "req_print": "wosid:1;cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_strs = [
                # interact info
                '[make_rtaserver_interact_info] line[0] interact_info[rta_url: "www.baidu.com"',
                'token: "baidu_token"',
                'rta_custom_token: "customer_token"',
                'rta_ids: 1001',
                'rta_ids: 1002',
                'timeout: 100',
                'cache_time: 1',
                'flow_type: UNION',
                'os_major_version: 12',
                # common info
                'add rtaserver common_info[src_id: 1251 cmatchs: 672 os_type: IOS device_id: "device_id_0"'
                ' device_id_encrypt_type: ORIGINAL user_ip_v4: "127.0.0.1" user_ip_v6: "" redis_hash_format: true',
                # send to feedproxy
                'copy rtaserver_res from rtaserver_ctx for feedproxy'
                ]

        for exp_str in exp_strs:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_interact_rtaserver_with_android(self):
        """ test interact_rtaserver normal case with android"""
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_strs = [
                # interact info
                '[make_rtaserver_interact_info] line[0] interact_info[rta_url: "www.baidu.com"',
                'token: "baidu_token"',
                'rta_custom_token: "customer_token"',
                'rta_ids: 1001',
                'rta_ids: 1002',
                'timeout: 100',
                'cache_time: 1',
                'flow_type: UNION',
                'android_device_brand_type: 10',
                'os_major_version: 12',
                'cuid: "A377367517B4C7570DE8A5B1EB191DD2"',
                'cuid_md5: "3af61684c58c0ddd4b3aab17fbb8c17c"',
                # common info
                'add rtaserver common_info[src_id: 1251 cmatchs: 672 os_type: ANDROID device_id: "device_id_0"'
                ' device_id_encrypt_type: ORIGINAL user_ip_v4: "127.0.0.1" user_ip_v6: "" redis_hash_format: true',
                # send to feedproxy
                'copy rtaserver_res from rtaserver_ctx for feedproxy'
                ]
        for exp_str in exp_strs:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_interact_rtaserver_with_media_id(self):
        """ test interact_rtaserver normal case with media_id"""
        confdict = {
                "src_num": 1,
                "src_id_0": 1251,
                "req_num_0": 2,
                "passport": 987654321,
                "baidu_id": "9EE5CDEAA29D10B31F940C434A447B9D",
                "general_trans_data": json.dumps(self.general_trans_data),
                "shown_info": "",
                "req_print": "wosid:1;cuid:A377367517B4C7570DE8A5B1EB191DD2",
                "adx_req_trans":"{\"id\":\"123\",\"adslot\":[ \
                        {\"adinfo\":{\"context\":{\"mediumGroup\":11, \"sceneGroup\":1111}}}, \
                        {\"adinfo\":{\"context\":{\"mediumGroup\":22, \"sceneGroup\":2222}}}, \
                        {\"adinfo\":{\"context\":{\"mediumGroup\":33, \"sceneGroup\":3333}}} \
                        ]}"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        # set feed dict stub
        tu_to_media_id_dict = TuMappingMediaId()
        tu_to_media_id_dict.append(**{"tu": "1251_tu", "media_id": 1251})
        tu_to_media_id_dict.append(**{"tu": "*", "media_id": 0})
        self.t.feedas.setReloadFile(TuMappingMediaId, tu_to_media_id_dict)

        switches = {
                "DYNC_monitor_url_add_media_id": "1",
                "DYNC_pdd_support_rta_bid": "1",
                "DYNC_add_adx_trans": "1",
                "DYNC_bes_media_info": "1",
                "DYNC_enable_bes_media_group_mapping": "1",
                "DYNC_add_bes_field":"1",
                "DYNC_add_bes_related_field":"1",
                "DYNC_adx_blacklist_info":"1",
                "DYNC_add_iad_ex": 1,
                "DYNC_fix_iad_ex": 1,
                "DYNC_add_iad_ex_asp": 1}

        self.t.feedas.setConfsValue("switches", **switches)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_strs = [
                # common info
                'add rtaserver common_info[src_id: 1251 cmatchs: 672 os_type: IOS device_id: "device_id_0"'
                ' device_id_encrypt_type: ORIGINAL user_ip_v4: "127.0.0.1" user_ip_v6: "" redis_hash_format: true'
                ' media_id: 1251 bes_media_group: 11 installed_app_list: 2',
                # send to feedproxy
                'copy rtaserver_res from rtaserver_ctx for feedproxy',
                ]

        for exp_str in exp_strs:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_interact_rtaserver_with_dynmaic_request_timeout(self):
        """ test interact_rtaserver normal case with dynamic request timeout"""
        self.t.feedas.ModifyConfByCfmod("global_params", "rta_prefetch_request_timeout", "120")

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = 'set rta prefetch request_timeout[120]'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_interact_rtaserver_with_hit_blacklist(self):
        """ test interact_rtaserver with hit_blacklist"""
        rta_user_cmatch_appsid_blacklist = RtaUserCmatchAppsidBlackList()
        rta_user_cmatch_appsid_blacklist.append(**{"api_url": "www.baidu.com",
            "cmatch": "672", "appsid": "app_sid_0"})
        self.t.feedas.setReloadFile(RtaUserCmatchAppsidBlackList, rta_user_cmatch_appsid_blacklist)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "api_url[www.baidu.com] cmatch[672] app_sid[app_sid_0] hit rta_user_cmatch_appsid_blacklist"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_interact_rtaserver_with_qps_limit(self):
        """ test interact_rtaserver with qps_limit"""
        rta_user_qps_limit = RtaUserQpsLimit()
        rta_user_qps_limit.append(**{"api_url": "www.baidu.com", "request_probs": 0.5})
        self.t.feedas.setReloadFile(RtaUserQpsLimit, rta_user_qps_limit)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "update qps_limit to 0.500000"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_skip_interact_rtaserver_with_empty_deviceid(self):
        """ test skip interact_rtaserver with empty deviceid"""

        self.general_trans_data = {
                "data_type": "feedas",
                "trans_info_list": [
                    {"key": "device_id_encrypt_type", "value": "0"},
                    {"key": "device_id", "value": ""} ]}

        confdict = {
                "src_num": 1,
                "src_id_0": 1251,
                "req_num_0": 2,
                "passport": 987654321,
                "baidu_id": "9EE5CDEAA29D10B31F940C434A447B9D",
                "general_trans_data": json.dumps(self.general_trans_data),
                "shown_info": "",
                "req_print": "wosid:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "device_id is empty"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_interact_rtaserver_with_hit_user_app(self):
        """ test interact_rtaserver with hit user_app"""
        confdict = {"DYNC_enable_rtaserver_user_app": 1,
                    "DYNC_add_iad_ex": 1,
                    "DYNC_fix_iad_ex": 1,
                    "DYNC_add_iad_ex_asp": 1,
                    }
        self.t.feedas.setConfsValue("switches", **confdict)

        rta_user_app = RtaUserAppDict()
        rta_user_app.append(**{"api_url": "www.baidu.com", "appbit": 1, "app_type": 0})
        self.t.feedas.setReloadFile(RtaUserAppDict, rta_user_app)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "api_url[www.baidu.com] appbit[1] hit rta_user_app_dict"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_interact_rtaserver_with_user_app(self):
        """ test interact_rtaserver with user_app"""
        confdict = {"DYNC_enable_rtaserver_user_app": 1}
        self.t.feedas.setConfsValue("switches", **confdict)

        rta_user_app = RtaUserAppDict()
        rta_user_app.append(**{"api_url": "tieba.baidu.com", "appbit": 1, "app_type": 0})
        self.t.feedas.setReloadFile(RtaUserAppDict, rta_user_app)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "not find api_url[www.baidu.com]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_interact_rtaserver_with_random(self):
        """ test interact_rtaserver with random"""
        self.t.feedas.ModifyConfByCfmod("global_params", "rtaserver_random", "100")
        confdict = {"DYNC_enable_rtaserver_user_app": 1}
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "not interact rta_server for random"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))

        self.t.feedas.ModifyConfByCfmod("global_params", "rtaserver_random", "0")
        confdict = {"DYNC_enable_rtaserver_random": 1}
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "not interact rta_server for random"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_interact_rtaserver_with_cmatch_blacklist(self):
        """ test interact_rtaserver with camtch blacklist"""
        self.t.feedas.ModifyConfByCfmod("global_params", "rta_user_cmatch_blacklist", "672")
        confdict = {"DYNC_enable_rtaserver_user_app": 1}
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "cmatch[672] hit rta_user_cmatch_blacklist"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_interact_rtaserver_with_ovlexp(self):
        """ test interact_rtaserver with ovlexp """
        self.t.feedas.restart()
        self.t.tester.sendReq('-e 1001#1#DYNC_just_test_yacl_merge:1@rtaserver')

        exp_str = "ovlexp params[0]: name[DYNC_just_test_yacl_merge], value[1], rtaserver_ovlexp"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_interact_rtaserver_rta_exp_id(self):
        """ test interact_rtaserver rta exp id """
        confdict = {"DYNC_enable_bes_rta_exp_id": 1}
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("enable_rta_exp_id", "yes")

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "BesRtaUtils make_rtaserver_interact_info: token[baidu_token] has exp_info"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "BesRtaUtils make_rtaserver_interact_info: set exp_id[33]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "rta_exp_info token[baidu_token] exp_id[33]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "rta_exp_info token[754692743643ffea45] exp_id[23]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testBesRtaAddCaidAaidBtUt(self):
        """ besrta ios add caid,aaid,bt,ut """
        
        switches = {
                "DYNC_configurable_wildcard_from_afd":1,
                "DYNC_wildcard_url_encode":1,
                "DYNC_enable_rta_ios_add_caid_aaid_bt_ut":1,
                "DYNC_add_adx_trans":"1",
                "DYNC_parse_caid_in_bes":"1",
                }
        self.t.feedas.setConfsValue("switches", **switches)

        
        self.general_trans_data = {
                "data_type": "feedas",
                "trans_info_list": [
                    {"key": "device_id", "value": "\0"},
                    {"key": "os_version", "value": "12.2.1"},
                    {"key": "boot_sec_time", "value": "123"},
                    {"key": "sys_file_time", "value": "456"},
                    {"key": "app_sid", "value": "app_sid_0"}]}
        
        adx_req_trans = "{\"id\":\"123\",\"mobile\":{ \"id\": [ \
                {\"type\": 14, \"id\": \"caid_1\", \
                \"generate_timestamp\": \"1605515747\", \"version\": \"20201230\", \"vendor\": 1}, \
                {\"type\": 14, \"id\": \"aaid\", \
                \"generate_timestamp\": \"1605515747\", \"version\": \"00\", \"vendor\": 2}, \
                {\"type\": 14, \"id\": \"caid_2\", \
                \"generate_timestamp\": \"1605515747\", \"version\": \"20220601\", \"vendor\": 1}, \
                {\"type\": 14, \"id\": \"caid_3\", \
                \"generate_timestamp\": \"1605515747\", \"version\": \"00\", \"vendor\": 1} \
                ]}}"

        confdict = {
                "src_num": 1,
                "src_id_0": 1251,
                "req_num_0": 2,
                "passport": 987654321,
                "baidu_id": "9EE5CDEAA29D10B31F940C434A447B9D",
                "general_trans_data": json.dumps(self.general_trans_data),
                "adx_req_trans": adx_req_trans,
                "shown_info": "",
                "req_print": "wosid:1;cuid:A377367517B4C7570DE8A5B1EB191DD2"}

        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_strs = [
                "besrta get ios caid:[caid_1] version:[20201230]",
                "besrta get ios caid:[caid_2] version:[20220601]",
                "besrta get ios aaid:[aaid]",
                "rta get ios BT:[123]",
                "rta get ios UT:[456]",
                "get latest version caid[caid_1]",
                "besrta set latest_version_caid[caid_1] to device_id",
                "besrta add caid[caid_1] version[20201230] to common_info",
                "besrta add caid[caid_2] version[20220601] to common_info",
                "os_type: IOS device_id: \"caid_1\"",
                "device_id_encrypt_type: ORIGINAL",
                "aaid: \"aaid\"",
                "bt: \"123\" ut: \"456\" is_update_device_id: true"
            ]

        for exp_str in exp_strs:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
    
    def test_interact_rtaserver_rta_bt_ut_check(self):
        """ test interact_rtaserver rta bt ut check """
        switches = {
                "DYNC_bes_rta_antou_open": 1,
                "DYNC_configurable_wildcard_from_afd":1,
                "DYNC_wildcard_url_encode":1,
                "DYNC_enable_rta_ios_add_caid_aaid_bt_ut":1,
                "DYNC_add_adx_trans":1,
                "DYNC_parse_caid_in_bes":1,
                "DYNC_bes_rta_fix_bt_ut":1,
                "DYNC_bes_add_btut_to_asp_log":1,
                }
        self.t.feedas.setConfsValue("switches", **switches)

        self.general_trans_data = {
                "data_type": "feedas",
                "trans_info_list": [
                    {"key": "device_id", "value": "\0"},
                    {"key": "os_version", "value": "12.2.1"},
                    {"key": "boot_sec_time", "value": "1660435307"},
                    {"key": "sys_file_time", "value": "1646714162.395904"},
                    {"key": "app_sid", "value": "app_sid_0"}]}
        
        adx_req_trans = "{\"id\":\"123\",\"mobile\":{ \"id\": [ \
                {\"type\": 14, \"id\": \"caid_1\", \
                \"generate_timestamp\": \"1605515747\", \"version\": \"20201230\", \"vendor\": 1}, \
                {\"type\": 14, \"id\": \"aaid\", \
                \"generate_timestamp\": \"1605515747\", \"version\": \"00\", \"vendor\": 2}, \
                {\"type\": 14, \"id\": \"caid_2\", \
                \"generate_timestamp\": \"1605515747\", \"version\": \"20220601\", \"vendor\": 1}, \
                {\"type\": 14, \"id\": \"caid_3\", \
                \"generate_timestamp\": \"1605515747\", \"version\": \"00\", \"vendor\": 1} \
                ]}}"

        confdict = {
                "src_num": 1,
                "src_id_0": 1251,
                "req_num_0": 2,
                "passport": 987654321,
                "baidu_id": "9EE5CDEAA29D10B31F940C434A447B9D",
                "general_trans_data": json.dumps(self.general_trans_data),
                "adx_req_trans": adx_req_trans,
                "shown_info": "",
                "req_print": "wosid:1;cuid:A377367517B4C7570DE8A5B1EB191DD2"}

        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "rta_ios_bt[1660435307] is ok"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "rta_ios_ut[1646714162.395904] is ok"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "set ios bt[1660435307] ut[1646714162.395904] to asp log"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
    
    def test_interact_rtaserver_rta_antou_open(self):
        """ test interact_rtaserver rta antou open """
        switches = {
                "DYNC_bes_rta_antou_open": 1,
                "DYNC_configurable_wildcard_from_afd":1,
                "DYNC_wildcard_url_encode":1,
                "DYNC_enable_rta_ios_add_caid_aaid_bt_ut":1,
                "DYNC_add_adx_trans":1,
                "DYNC_parse_caid_in_bes":1,
                "DYNC_bes_rta_fix_bt_ut":1,
                }
        self.t.feedas.setConfsValue("switches", **switches)

        bes_rta_antou_appsid = BesRtaAntouAppsidWhiteDict()
        bes_rta_antou_appsid.append(**{"app_sid": "1251_appsid"})
        self.t.feedas.setReloadFile(BesRtaAntouAppsidWhiteDict, bes_rta_antou_appsid)

        bes_rta_antou_token = BesRtaAntouTokenWhiteDict()
        bes_rta_antou_token.append(**{"token": "baidu_token"})
        self.t.feedas.setReloadFile(BesRtaAntouTokenWhiteDict, bes_rta_antou_token)

        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key": "device_id", "value": "2153215435"},' \
                '{"key":"refresh_count","value":"5"},' \
                '{"key":"app_sid", "value":"test_appsid"},' \
                '{"key":"tu", "value":"test_tu"}, {"key": "fenrun_1251", "value_list":[' \
                    '{"key":"wi","value":"1251_wi"},' \
                    '{"key":"fn","value":"1251_fn"},' \
                    '{"key":"ctk","value":"1251_ctk"},' \
                    '{"key":"tu","value":"1251_tu_id"},' \
                    '{"key":"adclass", "value":"1251_adclass"},' \
                    '{"key":"tm","value":"1251_tm"},' \
                    '{"key":"acid","value":"1251_acid"},' \
                    '{"key":"sdk_v","value":"1251_sdkv"},' \
                    '{"key":"ssp","value":"1251_ssp"},' \
                    '{"key":"td","value":"1251_td"},' \
                    '{"key":"ch","value":"1251_ch"},' \
                    '{"key":"nttp","value":"1251_nttp"},' \
                    '{"key":"app_sid","value":"1251_appsid"}]}]}'
        
        adx_req_trans = "{\"id\":\"123\",\"mobile\":{ \"id\": [ \
                {\"type\": 14, \"id\": \"caid_1\", \
                \"generate_timestamp\": \"1605515747\", \"version\": \"20201230\", \"vendor\": 1}, \
                {\"type\": 14, \"id\": \"aaid\", \
                \"generate_timestamp\": \"1605515747\", \"version\": \"00\", \"vendor\": 2}, \
                {\"type\": 14, \"id\": \"caid_2\", \
                \"generate_timestamp\": \"1605515747\", \"version\": \"20220601\", \"vendor\": 1}, \
                {\"type\": 14, \"id\": \"caid_3\", \
                \"generate_timestamp\": \"1605515747\", \"version\": \"00\", \"vendor\": 1} \
                ]}}"

        confdict = {
                "src_num": 1,
                "src_id_0": 1251,
                "req_num_0": 2,
                "passport": 987654321,
                "baidu_id": "9EE5CDEAA29D10B31F940C434A447B9D",
                "general_trans_data": general_trans_data,
                "adx_req_trans": adx_req_trans,
                "shown_info": "",
                "req_print": "wosid:1;cuid:A377367517B4C7570DE8A5B1EB191DD2"}

        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "app_sid[1251_appsid] token[baidu_token] use rta antou"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
    
    def test_interact_rtaserver_ios_empty_dev(self):
        """ test interact_rtaserver ios empty dev """
        switches = {
                "DYNC_enable_rta_ios_empty_dev":1,
                "DYNC_enable_rta_ios_fix_caid_aaid":1,
                "DYNC_enable_rta_ios_empty_skip_entity":1,
                "DYNC_configurable_wildcard_from_afd":1,
                "DYNC_wildcard_url_encode":1,
                "DYNC_enable_rta_ios_add_caid_aaid_bt_ut":1,
                "DYNC_add_adx_trans":1,
                "DYNC_parse_caid_in_bes":1,
                "DYNC_bes_rta_fix_bt_ut":1,
                }
        self.t.feedas.setConfsValue("switches", **switches)

        bes_ios_null_device_token_white_dict = BesIosNullDeviceTokenWhiteDict()
        bes_ios_null_device_token_white_dict.append(**{"token": "baidu_token"})
        self.t.feedas.setReloadFile(BesIosNullDeviceTokenWhiteDict, bes_ios_null_device_token_white_dict)

        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key": "device_id", "value": ""},' \
                '{"key":"refresh_count","value":"5"},' \
                '{"key":"app_sid", "value":"test_appsid"},' \
                '{"key":"tu", "value":"test_tu"}, {"key": "fenrun_1251", "value_list":[' \
                    '{"key":"wi","value":"1251_wi"},' \
                    '{"key":"fn","value":"1251_fn"},' \
                    '{"key":"ctk","value":"1251_ctk"},' \
                    '{"key":"tu","value":"1251_tu_id"},' \
                    '{"key":"adclass", "value":"1251_adclass"},' \
                    '{"key":"tm","value":"1251_tm"},' \
                    '{"key":"acid","value":"1251_acid"},' \
                    '{"key":"sdk_v","value":"1251_sdkv"},' \
                    '{"key":"ssp","value":"1251_ssp"},' \
                    '{"key":"td","value":"1251_td"},' \
                    '{"key":"ch","value":"1251_ch"},' \
                    '{"key":"nttp","value":"1251_nttp"},' \
                    '{"key":"app_sid","value":"1251_appsid"}]}]}'
        
        confdict = {
                "src_num": 1,
                "src_id_0": 1251,
                "req_num_0": 2,
                "passport": 987654321,
                "baidu_id": "9EE5CDEAA29D10B31F940C434A447B9D",
                "general_trans_data": general_trans_data,
                "shown_info": "",
                "req_print": "wosid:1;cuid:A377367517B4C7570DE8A5B1EB191DD2"}

        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "device_id is empty."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ios empty device set null"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ios device[] device_id_is_valid[0] ios_device_id_all_null[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ios_device_id_all_null token[baidu_token] interact rtaserver"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
    
    def test_rta_ios_balance_key_update(self):
        """ test rta ios balance key update """
        switches = {
                "DYNC_enable_rta_ios_empty_dev":1,
                "DYNC_update_rta_ios_balance_key":1,
                "DYNC_enable_rta_ios_fix_caid_aaid":1,
                "DYNC_enable_rta_ios_empty_skip_entity":1,
                "DYNC_configurable_wildcard_from_afd":1,
                "DYNC_wildcard_url_encode":1,
                "DYNC_enable_rta_ios_add_caid_aaid_bt_ut":1,
                "DYNC_add_adx_trans":1,
                "DYNC_parse_caid_in_bes":1,
                "DYNC_bes_rta_fix_bt_ut":1,
                }
        self.t.feedas.setConfsValue("switches", **switches)

        bes_ios_null_device_token_white_dict = BesIosNullDeviceTokenWhiteDict()
        bes_ios_null_device_token_white_dict.append(**{"token": "baidu_token"})
        self.t.feedas.setReloadFile(BesIosNullDeviceTokenWhiteDict, bes_ios_null_device_token_white_dict)

        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key": "device_id", "value": ""},' \
                '{"key": "encoded_ua_new", "value": "1431423651423"},' \
                '{"key":"refresh_count","value":"5"},' \
                '{"key":"app_sid", "value":"test_appsid"},' \
                '{"key":"tu", "value":"test_tu"}, {"key": "fenrun_1251", "value_list":[' \
                    '{"key":"wi","value":"1251_wi"},' \
                    '{"key":"fn","value":"1251_fn"},' \
                    '{"key":"ctk","value":"1251_ctk"},' \
                    '{"key":"tu","value":"1251_tu_id"},' \
                    '{"key":"adclass", "value":"1251_adclass"},' \
                    '{"key":"tm","value":"1251_tm"},' \
                    '{"key":"acid","value":"1251_acid"},' \
                    '{"key":"sdk_v","value":"1251_sdkv"},' \
                    '{"key":"ssp","value":"1251_ssp"},' \
                    '{"key":"td","value":"1251_td"},' \
                    '{"key":"ch","value":"1251_ch"},' \
                    '{"key":"nttp","value":"1251_nttp"},' \
                    '{"key":"app_sid","value":"1251_appsid"},' \
                    '{"key":"encoded_ua_new","value":"1431423651423"}]}]}'
        
        confdict = {
                "src_num": 1,
                "src_id_0": 1251,
                "req_num_0": 2,
                "passport": 987654321,
                "baidu_id": "9EE5CDEAA29D10B31F940C434A447B9D",
                "general_trans_data": general_trans_data,
                "shown_info": "",
                "req_print": "wosid:1;cuid:A377367517B4C7570DE8A5B1EB191DD2"}

        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "generate_ios_nodeviceid_key[1431423651423127.0.0.1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "set ios_nodeviceid_key[1431423651423127.0.0.1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "use common_info device_id generate balance_keyid"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
    
    def testBesRtaAddPaid(self):
        """ besrta ios add paid """
        
        switches = {
                "DYNC_configurable_wildcard_from_afd":1,
                "DYNC_wildcard_url_encode":1,
                "DYNC_enable_rta_ios_add_caid_aaid_bt_ut":1,
                "DYNC_add_adx_trans":"1",
                "DYNC_enable_parse_paid":"1",
                "DYNC_url_wildcard_add_paid":"1",
                }
        self.t.feedas.setConfsValue("switches", **switches)

        
        self.general_trans_data = {
                "data_type": "feedas",
                "trans_info_list": [
                    {"key": "device_id", "value": "\0"},
                    {"key": "os_version", "value": "12.2.1"},
                    {"key": "boot_sec_time", "value": "123"},
                    {"key": "sys_file_time", "value": "456"},
                    {"key": "app_sid", "value": "app_sid_0"}]}
        
        adx_req_trans = "{\"id\":\"123\",\"mobile\":{ \"platform\": 1, \
                        \"boost_time\": {\"sec\": 1657043138}, \
                        \"sys_update_time\": {\"sec\": 1647545826, \"nsec\": 588793}, \
                        \"file_boot_time\": {\"sec\": 1647545718, \"nsec\": 125795458} \
                        }}"

        confdict = {
                "src_num": 1,
                "src_id_0": 1251,
                "req_num_0": 2,
                "passport": 987654321,
                "baidu_id": "9EE5CDEAA29D10B31F940C434A447B9D",
                "general_trans_data": json.dumps(self.general_trans_data),
                "adx_req_trans": adx_req_trans,
                "shown_info": "",
                "req_print": "wosid:1;cuid:A377367517B4C7570DE8A5B1EB191DD2"}

        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_strs = [
"file_boot_time[1647545718.125795458] sys_update_time[1647545826.588793] boot_sec_time[1657043138] \
paid[28944d97b8a6e9b5d409f4cd2d2b850b-b85d794da3728e1ab115c3ad709e64d2-00f1c522fc69f43079d73fcb3fa6d405]",
"rtaserver set \
paid[28944d97b8a6e9b5d409f4cd2d2b850b-b85d794da3728e1ab115c3ad709e64d2-00f1c522fc69f43079d73fcb3fa6d405]",
            ]

        for exp_str in exp_strs:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testBesRtaUpdatePaid(self):
        """ besrta ios update paid """
        
        switches = {
                "DYNC_configurable_wildcard_from_afd":1,
                "DYNC_wildcard_url_encode":1,
                "DYNC_enable_rta_ios_add_caid_aaid_bt_ut":1,
                "DYNC_add_adx_trans":"1",
                "DYNC_enable_parse_paid":"1",
                "DYNC_url_wildcard_add_paid":"1",
                "DYNC_pdd_paid_update":"1",
                "DYNC_add_paid_k_field":"1"
                }
        self.t.feedas.setConfsValue("switches", **switches)

        
        self.general_trans_data = {
                "data_type": "feedas",
                "trans_info_list": [
                    {"key": "device_id", "value": "\0"},
                    {"key": "os_version", "value": "12.2.1"},
                    {"key": "boot_sec_time", "value": "123"},
                    {"key": "sys_file_time", "value": "456"},
                    {"key": "app_sid", "value": "app_sid_0"}]}
        
        adx_req_trans = "{\"id\":\"123\",\"mobile\":{ \"platform\": 1, \
                        \"boost_time\": {\"sec\": 1657043138}, \
                        \"file_boot_time\": {\"sec\": 1647545718, \"nsec\": 125795458} \
                        }}"

        confdict = {
                "src_num": 1,
                "src_id_0": 1251,
                "req_num_0": 2,
                "passport": 987654321,
                "baidu_id": "9EE5CDEAA29D10B31F940C434A447B9D",
                "general_trans_data": json.dumps(self.general_trans_data),
                "adx_req_trans": adx_req_trans,
                "shown_info": "",
                "req_print": "wosid:1;cuid:A377367517B4C7570DE8A5B1EB191DD2"}

        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_strs = [
"file_boot_time[1647545718.125795458] sys_update_time[null] boot_sec_time[1657043138] \
paid[28944d97b8a6e9b5d409f4cd2d2b850b-37a6259cc0c1dae299a7866489dff0bd-00f1c522fc69f43079d73fcb3fa6d405]",
"rtaserver set \
paid[28944d97b8a6e9b5d409f4cd2d2b850b-37a6259cc0c1dae299a7866489dff0bd-00f1c522fc69f43079d73fcb3fa6d405]",
            ]

        for exp_str in exp_strs:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_interact_rtaserver_ios_idfa(self):
        """ test interact_rtaserver ios idfa """
        switches = {
                "DYNC_enable_rta_ios_empty_dev":1,
                "DYNC_enable_rta_ios_fix_caid_aaid":1,
                "DYNC_enable_rta_ios_empty_skip_entity":1,
                "DYNC_configurable_wildcard_from_afd":1,
                "DYNC_wildcard_url_encode":1,
                "DYNC_enable_rta_ios_add_caid_aaid_bt_ut":1,
                "DYNC_add_adx_trans":1,
                "DYNC_parse_caid_in_bes":1,
                "DYNC_bes_rta_fix_bt_ut":1,
                "DYNC_rtaserver_update_idfa":1
                }
        self.t.feedas.setConfsValue("switches", **switches)

        bes_ios_null_device_token_white_dict = BesIosNullDeviceTokenWhiteDict()
        bes_ios_null_device_token_white_dict.append(**{"token": "baidu_token"})
        self.t.feedas.setReloadFile(BesIosNullDeviceTokenWhiteDict, bes_ios_null_device_token_white_dict)

        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key": "device_id_encrypt_type", "value": "0"},' \
                '{"key": "device_id", "value": "5234e12dhcgsdg"},' \
                '{"key":"refresh_count","value":"5"},' \
                '{"key":"app_sid", "value":"test_appsid"},' \
                '{"key":"tu", "value":"test_tu"}, {"key": "fenrun_1251", "value_list":[' \
                    '{"key":"wi","value":"1251_wi"},' \
                    '{"key":"fn","value":"1251_fn"},' \
                    '{"key":"ctk","value":"1251_ctk"},' \
                    '{"key":"tu","value":"1251_tu_id"},' \
                    '{"key":"adclass", "value":"1251_adclass"},' \
                    '{"key":"tm","value":"1251_tm"},' \
                    '{"key":"acid","value":"1251_acid"},' \
                    '{"key":"sdk_v","value":"1251_sdkv"},' \
                    '{"key":"ssp","value":"1251_ssp"},' \
                    '{"key":"td","value":"1251_td"},' \
                    '{"key":"ch","value":"1251_ch"},' \
                    '{"key":"nttp","value":"1251_nttp"},' \
                    '{"key":"app_sid","value":"1251_appsid"}]}]}'
        
        confdict = {
                "src_num": 1,
                "src_id_0": 1251,
                "req_num_0": 2,
                "passport": 987654321,
                "baidu_id": "9EE5CDEAA29D10B31F940C434A447B9D",
                "general_trans_data": general_trans_data,
                "shown_info": "",
                "req_print": "wosid:1;cuid:A377367517B4C7570DE8A5B1EB191DD2"}

        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        
        exp_str = "rtaserver set idfa[5234e12dhcgsdg]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
    
    def testParseMobilePaid(self):
        """ besrta parse mobile paid """
        
        switches = {
                "DYNC_configurable_wildcard_from_afd":1,
                "DYNC_wildcard_url_encode":1,
                "DYNC_enable_rta_ios_add_caid_aaid_bt_ut":1,
                "DYNC_add_adx_trans":"1",
                "DYNC_enable_parse_paid":"1",
                "DYNC_url_wildcard_add_paid":"1",
                "DYNC_pdd_paid_update":"1",
                "DYNC_add_paid_k_field":"1",
                "DYNC_parse_mobile_paid":"1",
                }
        self.t.feedas.setConfsValue("switches", **switches)

        
        self.general_trans_data = {
                "data_type": "feedas",
                "trans_info_list": [
                    {"key": "device_id", "value": "\0"},
                    {"key": "os_version", "value": "12.2.1"},
                    {"key": "boot_sec_time", "value": "123"},
                    {"key": "sys_file_time", "value": "456"},
                    {"key": "app_sid", "value": "app_sid_0"}]}
        
        adx_req_trans = "{\"id\":\"123\",\"mobile\":{ \"platform\": 1, \
                        \"boost_time\": {\"sec\": 1657043138}, \
                        \"file_boot_time\": {\"sec\": 1647545718, \"nsec\": 125795458}, \
                        \"paid\": \"421243-ggcus-35125\" \
                        }}"

        confdict = {
                "src_num": 1,
                "src_id_0": 1251,
                "req_num_0": 2,
                "passport": 987654321,
                "baidu_id": "9EE5CDEAA29D10B31F940C434A447B9D",
                "general_trans_data": json.dumps(self.general_trans_data),
                "adx_req_trans": adx_req_trans,
                "shown_info": "",
                "req_print": "wosid:1;cuid:A377367517B4C7570DE8A5B1EB191DD2"}

        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_strs = [
            "parse_mobile_paid paid[421243-ggcus-35125]",
            "rtaserver set paid[421243-ggcus-35125]"
            ]

        for exp_str in exp_strs:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testSetRtaRefreshTime(self):
        """ testSetRtaRefreshTime """
        confdict = {"DYNC_rta_refresh_cache":1}
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = 'RtaserverProcessModule rta_refresh_cache_params_map size[1]'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "make_rtaserver_interact_info token[baidu_token] refresh_cache_time[1800]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testBesRtaUpdateUtBtFt(self):
        """ besrta ios update ut bt ft """
        
        switches = {
                "DYNC_configurable_wildcard_from_afd":1,
                "DYNC_wildcard_url_encode":1,
                "DYNC_enable_rta_ios_add_caid_aaid_bt_ut":1,
                "DYNC_add_adx_trans":"1",
                "DYNC_enable_parse_paid":"1",
                "DYNC_url_wildcard_add_paid":"1",
                "DYNC_bes_ios_ut_update":"1",
                "DYNC_pdd_paid_update":"1",
                }
        self.t.feedas.setConfsValue("switches", **switches)

        
        self.general_trans_data = {
                "data_type": "feedas",
                "trans_info_list": [
                    {"key": "device_id", "value": "\0"},
                    {"key": "os_version", "value": "12.2.1"},
                    {"key": "boot_sec_time", "value": "123"},
                    {"key": "sys_file_time", "value": "456"},
                    {"key": "app_sid", "value": "app_sid_0"},
                    {"key": "fbtime", "value": "1647545826,200793000"},
                    {"key": "sftime", "value": "1647545718,033209"}]}
        
        adx_req_trans = "{\"id\":\"123\",\"mobile\":{ \"platform\": 1, \
                        \"boost_time\": {\"sec\": 1657043138}, \
                        \"sys_update_time\": {\"sec\": 1647545826, \"nsec\": 588793}, \
                        \"file_boot_time\": {\"sec\": 1647545718, \"nsec\": 125795458} \
                        }}"

        confdict = {
                "src_num": 1,
                "src_id_0": 1251,
                "req_num_0": 2,
                "passport": 987654321,
                "baidu_id": "9EE5CDEAA29D10B31F940C434A447B9D",
                "general_trans_data": json.dumps(self.general_trans_data),
                "adx_req_trans": adx_req_trans,
                "shown_info": "",
                "req_print": "wosid:1;cuid:A377367517B4C7570DE8A5B1EB191DD2"}

        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_strs = [
                "bes_ios_ut_update file_boot_time[1647545826.200793000]",
                "bes_ios_ut_update sys_update_time[1647545718.033209]",
            ]

        for exp_str in exp_strs:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
