# -*- coding: gbk -*-
"""
@author: luobinghchun
@copyright: Baidu Inc
@date: 2024.7.16
"""

from lib.feedasmodule.feedas_import import *

class TestBesOcpcToOcpmBlackList(FeedAsCase):
    """
    Test Bes Ocpc To Ocpm by Black List
    """
    OWNER = "luobingchun"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []
    def setUp(self):
        """common configuration can be written here"""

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
                             '{"key":"tu","value":"1288tu"},' \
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
            "req_num_0":1,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "shown_info":"",
            "req_print":"wadptid:555555511118888; wuid:wiaui_1309841333_7833; \
                        wosid:1; wbwsver:IE_explorer; wosver:windows; \
                        wbwsid:800; wpt:2; cuid:A377367517B4C7570DE8A5B1EB191DD2"}

        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=prepare].plugin_desc[plugin_name=" \
                "set_ocpc_to_ocpm_mul_src].alive", 1)

    def test_case1(self):
        """
        test ocpc to ocpm by black list
        """

        confdict = {
            "DYNC_bes_ocpc_to_ocpm_v1":"1",
            "DYNC_bes_ocpc_to_ocpm_v8":"1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        bes_ocpc_to_ocpm_black_list_dict = BesOcpcToOcpmBlackListDict()
        bes_ocpc_to_ocpm_black_list_dict.append(**{"user_id":1, "unit_id":1})
        bes_ocpc_to_ocpm_black_list_dict.append(**{"user_id":1, "unit_id":0})
        self.t.feedas.setReloadFile(BesOcpcToOcpmBlackListDict, bes_ocpc_to_ocpm_black_list_dict)

        feedbsdata = FeedAsFeedProxyStubData()
        update = [
                {"user_id":1, "unit_id":1, "bid_type":3},
                {"user_id":1, "unit_id":0, "bid_type":3},
                {"user_id":2, "unit_id":2, "bid_type":3},]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "ocpc_to_ocpm->user_id[1] unit_id[1] seek black list dict succ[0] !!!"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "ocpc_to_ocpm->user_id[1] unit_id[0] seek black list dict succ[0] !!!"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "ocpc_to_ocpm->unit[2] set ocpm_level[1] charge_mode[4] "
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    
    def test_case2(self):
        """
        test ocpc to ocpm by white list
        """

        confdict = {
            "DYNC_bes_ocpc_to_ocpm_v1":"1",
            "DYNC_bes_ocpc_to_ocpm_v8":"0",
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        bes_ocpc_to_ocpm_mul_src_dict = BesOcpcToOcpmMulSrcDict()
        bes_ocpc_to_ocpm_mul_src_dict.append(**{"src_id":1288, "unit_id":1})
        self.t.feedas.setReloadFile(BesOcpcToOcpmMulSrcDict, bes_ocpc_to_ocpm_mul_src_dict)

        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"unit_id": 1, "bid_type": 3}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "ocpc_to_ocpm->srcid[1288] unit_id[1] seek dict succ[1] !!!"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ocpc_to_ocpm->unit[1] set ocpm_level[1] charge_mode[4] "
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))