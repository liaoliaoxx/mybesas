# -*- coding:gbk -*-
import os
import re
import sys
import time
import traceback
from lib.commonlib.component.basecomponent import *
from lib.commonlib.componentlib.basecomponentlib import *
import lib.commonlib.mytime as mytime
from lib.commonlib.util import check_path_contain
from lib.feedasmodule.feedas_common import *
from lib.feedasmodule.feedas_log import *
from lib.commonlib.ServerComponent import *
from lib.commonlib.imubconf import *

class FeedAsComp(ServerComponent):
    """
    """
    def __init__(self,thread_num,env_path,name,env_num=0,path=""):
        ServerComponent.__init__(self)
        self.path = path
        self.name = name
        self.env_path = env_path
        self.host_info={}
        if self.path == "":
            self.path = self.env_path + "/feedas/"
        self.env_num = env_num
        self.conf = {}
        self.conf_sets = {}
        self.ssvr_port = 0
        self.ubay_port = 0
        self.bs_port = 0
        self.ch_port = 0
        self.nks_port = 0
        self.xbm_port = 0
        self.bcsvr_port = 0
        self.vs_port = 0
        self.xbox_port = 0
        self.urlsvr_port = 0
        self.feed_proxy_port = 0
        self.new_predictor_port = 0
        self.adrest_port = 0
        self.redis_port = 0
        self.ListenPort = 0
        self.MoniterPort = 0
        self.FeedAsUbMonitorPort = 0
        self.feedpat_port = 0

        #新增端口,这里+1
        self.other_port_num = 1

        self.threads_num = 0 # detect if started by listen port
        self.conf['feedas'] = FeedAsConf(self,'feedas.conf',path=self.path+"/conf/feedas.conf", env_num=self.env_num)
        self.conf['switches'] = FeedAsConf(self,'switches.conf',path=self.path+"/conf/switches.conf", env_num=self.env_num)
        self.conf['gflags'] = FeedAsConf(self,'gflags.conf',path=self.path+"/conf/gflags.conf", env_num=self.env_num)
        self.conf['feed_src_info'] = FeedAsConf(self,'feedsrcinfoconf',path=self.path+"/conf/feed_src_info.conf", env_num=self.env_num)
        self.conf['src_mt_newstyle'] = FeedAsConf(self, 'feedsrcinfoconf', path = self.path + "/conf/src_mt_newstyle.conf", env_num = self.env_num)
        self.conf['baichuan_src_info'] = FeedAsConf(self,'baichuansrcinfoconf',path=self.path+"/conf/baichuan_src_info.conf", env_num=self.env_num)
        self.conf['src_info'] = FeedAsConf(self,'src_info.conf',path=self.path+"./conf/src_info.conf", env_num=self.env_num)
        self.conf['adcpm_fea_sign'] = FeedAsConf(self, 'adcpm_fea_sign.conf', \
                path = self.path + "./conf/adcpm_fea_sign.conf", env_num = self.env_num)
        self.conf['query_recommend'] = FeedAsConf(self, 'query_recommend.conf',path=self.path+"/conf/query_recommend.conf", env_num=self.env_num)
        self.conf['imas_tester'] = FeedAsConf(self, 'imas_tester.conf',path=self.path+"/conf/imas_tester.conf", env_num=self.env_num)
        self.conf['feed_proxy_connection'] = FeedAsConf(self, 'feedproxy_connection.conf', path=self.path+"/conf/feedproxy_connection.conf", env_num=self.env_num)
        self.conf['new_predictor_proxy'] = FeedAsConf(self, 'new_predictor_proxy.conf', path=self.path+"/conf/new_predictor_proxy.conf", env_num=self.env_num)
        self.conf['upin_connection'] = FeedAsConf(self, 'upin_connection.conf', path=self.path+"/conf/upin_connection.conf", env_num=self.env_num)
        self.conf['bes_rta_connection'] = FeedAsConf(self, 'bes_rta_connection.conf',
                path=self.path + "/conf/bes_rta_connection.conf", env_num=self.env_num)
        self.conf['rtaserver_connection'] = FeedAsConf(self, 'rtaserver_connection.conf',
                path=self.path + "/conf/rtaserver_connection.conf", env_num=self.env_num)
        self.conf['eyeserver_connection'] = FeedAsConf(self, 'eyeserver_connection.conf',
                path=self.path + "/conf/eyeserver_connection.conf", env_num=self.env_num)
        self.conf['rta_client_connection'] = FeedAsConf(self, 'rta_client_connection.conf',
                path=self.path + "/conf/rta_client_connection.conf", env_num=self.env_num)
        self.conf['new_predictor_connection'] = FeedAsConf(self, 'new_predictor_connection.conf', path=self.path+"/conf/new_predictor_connection.conf", env_num=self.env_num)
        self.conf['predictor_proxy_new'] = FeedAsConf(self, 'predictor_proxy_new.conf', path=self.path+"/conf/predictor_proxy.conf", env_num=self.env_num)
        self.conf['adrest_connection'] = FeedAsConf(self, 'adrest_connection.conf', path=self.path+"/conf/adrest_connection.conf", env_num=self.env_num)
        self.conf['feedpat_connection'] = FeedAsConf(self, 'feedpat_connection.conf',
                path = self.path + "/conf/feedpat_connection.conf", env_num=self.env_num)
        self.conf['redis_client'] = FeedAsConf(self, 'redis_client.conf',
                path = self.path + "/conf/redis_client.conf", env_num = self.env_num)
        self.conf['bes_redis_client'] = FeedAsConf(self, 'bes_redis_client.conf',
                path = self.path + "/conf/bes_redis_client.conf", env_num = self.env_num)
        self.conf['buy_sell_redis_client'] = FeedAsConf(self, 'buy_sell_redis_client.conf',
                path = self.path + "/conf/buy_sell_redis_client.conf", env_num = self.env_num)
        self.conf['force_attribution_redis_client'] = FeedAsConf(self, 'force_attribution_redis_client.conf',
                path = self.path + "/conf/force_attribution_redis_client.conf", env_num = self.env_num)
        self.conf['nl_redis_client'] = FeedAsConf(self, 'nl_redis_client.conf',
                path = self.path + "/conf/nl_redis_client.conf", env_num = self.env_num)
        self.conf['redis'] = FeedAsConf(self, 'redis.conf',
                path = self.path + "/conf/redis.conf", env_num = self.env_num)
        self.conf['redis_cluster'] = FeedAsConf(self, 'redis_cluster.conf',
                path = self.path + "/conf/redis_cluster.conf", env_num = self.env_num)
        self.conf['autobid_redis_client'] = FeedAsConf(self, 'autobid_redis_client.conf',
                path = self.path + "/conf/autobid_redis_client.conf", env_num = self.env_num)
        self.conf['one_click_lift_redis_client'] = FeedAsConf(self, 'one_click_lift_redis_client.conf',
                path = self.path + "/conf/one_click_lift_redis_client.conf", env_num = self.env_num)
        self.conf['rpc_service'] = FeedAsConf(self, 'rpc_service.conf',
                path = self.path + "/conf/rpc_service.conf", env_num = self.env_num)
        self.conf['xbm_gst'] = ImUbconf(self.path + "/conf/xbox_gstransport.conf")
        self.conf['xbm'] = ImUbconf(self.path+"/conf/feedas_xbmap_cts.conf")
        self.conf['pa_client_option'] = ImUbconf(self.path + "/conf/pa_client_option.conf")
        self.conf['strategy_plugin'] = FeedAsConf(self, 'strategy_plugin.conf',path=self.path+"/conf/strategy_plugin.conf", env_num=self.env_num)
        self.conf['strategy_plugin_params'] = FeedAsConf(self, 'strategy_plugin_params.conf',
                path=self.path+"/conf/strategy_plugin_params/strategy_plugin_params.conf", env_num=self.env_num)
        self.conf['show_control_exp'] = FeedAsConf(self, 'show_control_exp.conf',
                path = self.path + "/conf/show_control_exp.conf", env_num = self.env_num)
        self.conf['newstyle_show_control'] = FeedAsConf(self, 'newstyle_show_control.conf',
                path = self.path + "/conf/newstyle_show_control.conf", env_num = self.env_num)
        self.conf['cibao_control'] = FeedAsConf(self, 'cibao_control.conf',
                path = self.path + "/conf/cibao_control.conf", env_num = self.env_num)
        self.conf['cibao_wildcard'] = FeedAsConf(self, 'cibao_wildcard.conf',
                path = self.path + "/conf/cibao_wildcard.conf", env_num = self.env_num)
        self.conf['query_process'] = FeedAsConf(self, 'query_process.conf',path=self.path+"/conf/query_process.conf", env_num=self.env_num)
        self.conf['intent_xbox'] = FeedAsConf(self, 'intent_xbox.conf',path=self.path+"/conf/intent_xbox.conf", env_num=self.env_num)
        self.conf['freq_control'] = FeedAsConf(self, 'freq_control.conf',path=self.path+"/conf/freq_control.conf", env_num=self.env_num)
        self.conf['process_data'] = FeedAsConf(self, 'process_data.conf',path=self.path+"/conf/process_data.conf", env_num=self.env_num)
        self.conf['ann_search'] = FeedAsConf(self, 'ann_search.conf',path=self.path+"/conf/ann_search.conf", env_num=self.env_num)
        self.conf['predictor_models'] = FeedAsConf(self, 'predictor_models.conf',path=self.path+"/conf/predictor_models.conf", env_num=self.env_num)
        self.conf['new_predictor_models'] = FeedAsConf(self, 'new_predictor_models.conf',path=self.path+"/conf/new_predictor_models.conf", env_num=self.env_num)
        self.conf['gstransport'] = FeedAsConf(self, 'gstransport.conf',
                path = self.path + "/conf/gstransport.conf", env_num = self.env_num)
        self.conf['intent_xq'] = FeedAsConf(self, 'intent_xq.conf',path=self.path+"/conf/intent_xq.conf", env_num=self.env_num)
        self.conf['feedas_ub_monitor'] = FeedAsConf(self,'feedas_ub_monitor.conf',path=self.path+"/conf/feedas_ub_monitor.conf", env_num=self.env_num)
        self.conf['feedas_bcsvrconnect'] = FeedAsConf(self, 'feedas_bcsvrconnect.conf',
                path=self.path + "/conf/feedas_bcsvrconnect.conf", env_num=self.env_num)
        self.conf['gst_bcsvr_connection'] = FeedAsConf(self, 'gst_bcsvr_connection.conf',
                path=self.path + "/conf/gst_bcsvr_connection.conf", env_num=self.env_num)
        self.conf['modules'] = FeedAsConf(self, 'modules.conf',
                path=self.path + "/conf/modules.conf", env_num=self.env_num)
        self.conf['bes_framework'] = FeedAsConf(self, 'bes_framework.conf',
                path=self.path + "/conf/bes_framework.conf", env_num=self.env_num)
        self.conf['trochi_index_conf'] = FeedAsConf(self, 'trochi_index_conf.conf',
                path=self.path + "/conf/trochi_index_conf.conf", env_num=self.env_num)
        self.conf['quote_conf'] = FeedAsConf(self, 'quote_conf.conf',
                path=self.path + "/conf/quote_conf.conf", env_num=self.env_num)
        self.conf['global_params'] = FeedAsConf(self, 'global_params.conf',
                path=self.path + "/conf/global_params.conf", env_num=self.env_num)
        self.conf['global_srcid_params'] = FeedAsConf(self, 'global_srcid_params.conf',
                path=self.path + "/conf/global_srcid_params.conf", env_num=self.env_num)
        self.conf['src_mt_info'] = FeedAsConf(self, 'src_mt_info.conf',
                path=self.path + "/conf/src_mt_info.conf", env_num=self.env_num)
        self.conf['image_replace'] = FeedAsConf(self, 'image_replace.conf',
                path=self.path + "/conf/image_replace.conf", env_num=self.env_num)
        self.conf['otpa'] = FeedAsConf(self, 'otpa.conf',
                path=self.path + "/conf/otpa.conf", env_num=self.env_num)
        self.conf['pic_3to1_cmatch_info'] = FeedAsConf(self, 'pic_3to1_cmatch_info.conf',
                path=self.path + "/conf/pic_3to1_cmatch_info.conf", env_num=self.env_num)
        self.conf['proq_fea'] = FeedAsConf(self, 'proq_fea.conf',
                path=self.path + "/conf/proq_fea.conf", env_num=self.env_num)
        self.conf['fea_sign'] = FeedAsConf(self, 'fea_sign.conf',
                path=self.path + "/conf/fea_sign.conf", env_num=self.env_num)
        self.conf['image_fea_sign'] = FeedAsConf(self, 'image_fea_sign.conf',
                path=self.path + "/conf/image_fea_sign.conf", env_num=self.env_num)
        self.conf['mt_strategy'] = FeedAsConf(self, 'mt_strategy.conf',
                path=self.path + "/conf/mt_strategy.conf", env_num=self.env_num)
        self.conf['newstyle_mt_info'] = FeedAsConf(self, 'newstyle_mt_info.conf',
                path=self.path + "/conf/newstyle_mt_info.conf", env_num=self.env_num)
        self.conf['program'] = FeedAsConf(self, 'program.conf',
                path=self.path + "/conf/program.conf", env_num=self.env_num)
        self.conf['mt_size_info'] = FeedAsConf(self, 'mt_size_info.conf',
                path=self.path + "/conf/mt_size_info.conf", env_num=self.env_num)
        self.conf['monitor_control'] = FeedAsConf(self, 'monitor_control.conf',path=self.path+"/conf/monitor_control.conf", env_num=self.env_num)
        self.conf['bes_level_strategy'] = FeedAsConf(self, 'bes_level_strategy.conf',path=self.path+"/conf/bes_level_strategy.conf", env_num=self.env_num)
        self.conf['flow_level_strategy'] = FeedAsConf(self, 'flow_level_strategy.conf',path=self.path+"/conf/flow_level_strategy.conf", env_num=self.env_num)
        self.conf['src_params_ocpc'] = FeedAsConf(self, 'src_params_ocpc.conf',path=self.path+"/conf/src_params_ocpc.conf", env_num=self.env_num)
        self.conf['kfield_keys_info'] = FeedAsConf(self, 'kfield_keys_info.conf',
            path = self.path + "/conf/kfield_keys_info.conf", env_num = self.env_num)
        self.conf['src_geed_control'] = FeedAsConf(self, 'src_geed_control.conf',path=self.path+"/conf/src_geed_control.conf", env_num=self.env_num)
        self.conf['intentservice_connection'] = FeedAsConf(self, 'intentservice_connection.conf',
                path = self.path + "/conf/intentservice_connection.conf", env_num = self.env_num)
        self.conf['intentservice_req_conf'] = FeedAsConf(self, 'intentservice_req.conf',
                path=self.path + "/conf/intentservice_req.conf", env_num=self.env_num)
        self.conf['material_connection'] = FeedAsConf(self, 'material_connection.conf',
                path = self.path + "/conf/material_connection.conf", env_num = self.env_num)
        self.conf['style_plugin'] = FeedAsConf(self, 'style_plugin.conf',
                path = self.path + "/conf/style_plugin.conf", env_num = self.env_num)
        self.conf['ocpc_deep_transtype'] = FeedAsConf(self, 'ocpc_deep_transtype.conf',
                path = self.path + "/conf/ocpc_deep_transtype.conf", env_num = self.env_num)
        self.conf['cache_type_strategy'] = FeedAsConf(self, 'cache_type_strategy.conf',
                path = self.path + "/conf/cache_type_strategy.conf", env_num = self.env_num)
        self.conf['pa_adslot'] = FeedAsConf(self, 'pa_adslot.conf',
                path = self.path + "/conf/pa_adslot.conf", env_num = self.env_num)
        self.conf['pa_bdrp'] = FeedAsConf(self, 'pa_bdrp.conf',
                path = self.path + "/conf/pa_bdrp.conf", env_num = self.env_num)
        self.conf['pa_bes_device_enc'] = FeedAsConf(self, 'pa_bes_device_enc.conf',
                path = self.path + "/conf/pa_bes_device_enc.conf", env_num = self.env_num)
        self.conf['pa_exrt_prod_rec'] = FeedAsConf(self, 'pa_exrt_prod_rec.conf',
                path = self.path + "/conf/pa_exrt_prod_rec.conf", env_num = self.env_num)
        """self.conf['bank_account'] = FeedAsConf(self, 'bank_account.conf',
                path = self.path + "/conf/bank_account.conf", env_num = self.env_num)"""
        self.conf['pa_prod_opt_info'] = FeedAsConf(self, 'pa_prod_opt_info.conf',
                path = self.path + "/conf/pa_prod_opt_info.conf", env_num = self.env_num)
        self.conf['gst_brpc_switches'] = FeedAsConf(self, 'gst_brpc_switches.conf',
                path = self.path + "/conf/gst_brpc_switches.conf", env_num = self.env_num)
        self.conf['gstransport_predictor'] = FeedAsConf(self, 'gstransport_predictor.conf',
                path = self.path + "/conf/gstransport_predictor.conf", env_num = self.env_num)
        self.conf['pa_adrest'] = FeedAsConf(self, 'pa_adrest.conf',
                path = self.path + "/conf/pa_adrest.conf", env_num = self.env_num)
        self.conf['predictor_cache_redis_manager'] = FeedAsConf(self, 'predictor_cache_redis_manager.conf',
                path = self.path + "/conf/predictor_cache_redis_manager.conf", env_num = self.env_num)
        self.conf['feed_p_cache_reids'] = FeedAsConf(self, 'feed_p_cache_reids.conf',
                path = self.path + "/conf/feed_p_cache_reids.conf", env_num = self.env_num)
        self.conf['q_name_mapping'] = FeedAsConf(self, 'q_name_mapping.conf',
                path = self.path + "/conf/q_name_mapping.conf", env_num = self.env_num)
        self.conf['whole_log'] = FeedAsConf(self, 'whole_log.conf',
                path = self.path + "/conf/whole_log.conf", env_num = self.env_num)

        if not FeedAsConf.conf_timestamp.has_key(str(self.env_num)):
            FeedAsConf.conf_timestamp[str(self.env_num)] = time.time()+1000
        self.rollbackdict = {}  #回滚对象
        self.reload_file = {}
        self.wflog="feedas.log.wf"
        self.ntlog="feedas.log"
        self.wf_log = LogAnalysis(self.path + "/log/feedas.log.wf")
        self.fatal_log = LogAnalysis(self.env_path + "/fatal.txt")
        self.nt_log = LogAnalysis(self.path + "/log/feedas.log")
        self.fete_trace_request_log = LogAnalysis(self.path + "/log/fete_trace_request.log")
        self.fete_trace_response_log = LogAnalysis(self.path + "/log/fete_trace_response.log")

    def is_am_port_started(self):
        """检测am port是否监听"""
        cmd="netstat -nl | grep ':%s '" % self.MoniterPort
        output = xtssystem(cmd, output=True, errlevel="debug")[1]
        if output:
            return True
        else:
            return False

    def clear_core(self):
        """清理core文件"""
        core_files=[]
        if check_path_contain(self.env_path, "core.[1-9]*", True, core_files):
            for core in core_files:
                cmd = "rm -rf %s" % core
                os.system(cmd)

    def setconnection(self):

        #self.conf['feedas_ub_monitor'].setValue("ubmonitor_socket_port", getFreePort())
        #self.setFeedAsUbMonitorPort(getFreePort())
        self.conf['imas_tester'].setValue("CONN_PORT",str(self.ListenPort))
        self.conf['feedas'].setValue("LISTEN_PORT", str(self.ListenPort))
        self.conf['feedas_ub_monitor'].setValue("ubmonitor_socket_port", str(self.FeedAsUbMonitorPort))
        self.conf['feedas'].setValue("AM_PORT", str(self.MoniterPort))

        self.conf['feed_proxy_connection'].setValue("port", str(self.stub["feed_proxy_stub"].getListenPort()), 0)
        self.conf['rtaserver_connection'].setValue("port", str(self.stub["rtaserver_stub"].getListenPort()), 0)
        self.conf['eyeserver_connection'].setValue("port", str(self.stub["eyeserver_stub"].getListenPort()), 0)
        self.conf['new_predictor_connection'].setValue("port", str(self.stub["new_predictor_stub"].getListenPort()), 0)
        self.conf['adrest_connection'].setValue("port", str(self.stub["adrest_stub"].getListenPort()), 0)
        self.conf['feedpat_connection'].setValue("port", str(self.stub["feedpat_stub"].getListenPort()), 0)
        self.conf['redis_client'].setValue("redis_port",
                str(self.stub["redis_stub"].getListenPort()), 0)
        self.conf['bes_redis_client'].setValue("redis_port",
                str(self.stub["redis_stub"].getListenPort()), 0)
        self.conf['buy_sell_redis_client'].setValue("redis_port",
                str(self.stub["redis_stub"].getListenPort()), 0)
        self.conf['force_attribution_redis_client'].setValue("redis_port",
                str(self.stub["redis_stub"].getListenPort()), 0)
        self.conf['nl_redis_client'].setValue("redis_port",
                str(self.stub["redis_stub"].getListenPort()), 0)
        self.conf['feed_p_cache_reids'].setValue("redis_port",
                str(self.stub["redis_stub"].getListenPort()), 0)
        self.conf['autobid_redis_client'].setValue("redis_port",
                str(self.stub["redis_stub"].getListenPort()), 0)
        self.conf['one_click_lift_redis_client'].setValue("redis_port",
                str(self.stub["redis_stub"].getListenPort()), 0)
        self.conf['rpc_service'].setValue("port",
                str(self.stub["redis_stub"].getListenPort()), 0)
        self.conf['redis'].setValue("metainfo_bns", "127.0.0.1:" + str(self.stub["meta_info_stub"].getListenPort()), 0)
        self.conf['redis_cluster'].setValue("test_redis_port",
                str(self.stub["redis_stub"].getListenPort()), 0)
        #self.setLvlPort_Common("predictor_proxy_name","/conf/predictor_thin_connect/predictor_proxy.conf",self.stub["proxy_stub"].getListenPort())
        #self.setLvlPort_Common("predictor_inferior_proxy_name","/conf/predictor_thin_connect/predictor_proxy.conf",self.stub["proxy_stub"].getListenPort())

        self.setpa_client_option_connection(str(self.stub["pa_jd_updater_stub"].getListenPort()))
        self.setxbm_pb_connection(str(self.stub["xbm_pb_stub"].getListenPort()))
        self.conf['intentservice_connection'].setValue("port", str(self.stub["intentservice_stub"].getListenPort()), 0)
        os.system("touch "+self.path+"/conf/*")
        if not FeedAsConf.conf_timestamp.has_key(str(self.env_num)):
            FeedAsConf.conf_timestamp[str(self.env_num)] = time.time() + 10

    def setpa_client_option_connection(self, pa_client_option_port):
        """ set pa_client_option connection """
        # lenth = len(self.conf['xbc']["Dicts"]['Dict'])
        self.conf['pa_client_option']["client_option"][1]['server_desc'] = "list://127.0.0.1:%s" % str(
                pa_client_option_port)
        self.conf['pa_client_option']["client_option"][2]['server_desc'] = "list://127.0.0.1:%s" % str(
                pa_client_option_port)
        self.conf['pa_client_option'].dump_keepstamp()

    def setxbcconnection(self,xbox_port):
        lenth = len(self.conf['xbc']["Dicts"]['Dict'])
        for i in range(lenth):
            if i==1:
                self.conf['xbc']["Dicts"]['Dict'][i]['Part'][0]['IPPort'][0] = "127.0.0.1" +":" + str(xbox_port)
                self.conf['xbc']["Dicts"]['Dict'][i]['Part'][0]['IPPort'][1] = "127.0.0.1" +":" + str(xbox_port)
                self.conf['xbc']["Dicts"]['Dict'][i]['Part'][1]['IPPort'][0] = "127.0.0.1" +":" + str(xbox_port)
                self.conf['xbc']["Dicts"]['Dict'][i]['Part'][1]['IPPort'][1] = "127.0.0.1" +":" + str(xbox_port)
            else:
                self.conf['xbc']["Dicts"]['Dict'][i]['IPPort'][0] = "127.0.0.1" +":" + str(xbox_port)
        self.conf['xbc'].dump()

    #def setrankerconnection(self,rankerlisten_port):
     #   lenth = len(self.conf['ranker_connection']['Service']['Server'])
      #  for i in range(lenth):
       #     self.conf['ranker_connection']['Service']['Server'][i]['host_ip'] = "127.0.0.1"
        #    self.conf['ranker_connection']['Service']['Server'][i]['port'] = str(rankerlisten_port)
        #    self.conf['ranker_connection']['Service']['Server'][i]['offset'] = str(i)
        #self.conf['ranker_connection'].dump()

    def setclaydbnstconnection(self,claydblisten_port):
        lenth = len(self.conf['claydb_nst_connection']['Service']['Server'])
        for i in range(lenth):
            self.conf['claydb_nst_connection']['Service']['Server'][i]['host_ip'] = "127.0.0.1"
            self.conf['claydb_nst_connection']['Service']['Server'][i]['port'] = str(claydblisten_port)
            self.conf['claydb_nst_connection']['Service']['Server'][i]['offset'] = str(i)
        self.conf['claydb_nst_connection'].dump()

        #newstyle和curest使用同一个桩,因此gstransport配置一样
        for server_conf in self.conf['curest_connection']['Service']['Server']:
            server_conf['host_ip'] = "127.0.0.1"
            server_conf['port'] = str(claydblisten_port)
            server_conf['offset'] = str(i)
        self.conf['curest_connection'].dump()

    def setxbm_pb_connection(self,xbm_port):
        lenth = len(self.conf['xbm']["Mappers"])
        for i in range(lenth):
            gstid = str(self.conf['xbm']["Mappers"][i]['GSTransportID'])
            file_dir=self.conf['xbm_gst']['Services'][gstid]['NamingInfo']['ConfDir']
            file_name=self.conf['xbm_gst']['Services'][gstid]['NamingInfo']['ConfFile']
            xbm=ImUbconf(self.path+str(file_dir)+"/"+str(file_name))
            lth = len(xbm['Service']['Server'])
            if lth!=int(str(xbm['Service']['ServerCount'])):
                print "sever count is not right"
            for j in range(lth):
                xbm['Service']['Server'][j]['host_name']="127.0.0.1"
                xbm['Service']['Server'][j]['host_ip']="127.0.0.1"
                xbm['Service']['Server'][j]['port']=str(xbm_port)
            xbm.dump_keepstamp()

    def setsrc_individual_default_bs_num(self, value):
        self.conf['src_individual']["DEFAULT_BS_TRUNCATE_NUM"] = str(value)
        self.conf['src_individual'].dump()

    def setsrc_individual_conf(self, src_id, key, value):
        lenth = len(self.conf['src_individual']["mixer_src_conf"])
        for i in range(lenth):
            srcid= str(self.conf['src_individual']["mixer_src_conf"][i]['src_id'])
            if srcid == str(src_id):
              self.conf['src_individual']["mixer_src_conf"][i][key] = str(value)
        self.conf['src_individual'].dump()

    def setRecSrcInfoYaclConf(self, src_id, key, value):
        length = len(self.conf['rec_src_info_yacl']["rec_src_conf"])
        for i in range(length):
            conf_src_id = str(self.conf['rec_src_info_yacl']["rec_src_conf"][i]['src_id'])
            if str(src_id) == conf_src_id:
                self.conf['rec_src_info_yacl']["rec_src_conf"][i][key] = str(value)
        self.conf['rec_src_info_yacl'].dump()

    def setWnsDedupeInfo(self, platform_id, key, value):
        length = len(self.conf['wns_dedupe_info']["dedupe_conf"])
        for i in range(length):
            conf_platform_id = str(self.conf['wns_dedupe_info']["dedupe_conf"][i]['platform'])
            if str(platform_id) == conf_platform_id:
                self.conf['wns_dedupe_info']["dedupe_conf"][i][key] = str(value)
        self.conf['wns_dedupe_info'].dump()

    def setListenPort(self,port):
        self.ListenPort = port
        if self.ListenPort==0:
            raise Exception,"ListenPort is 0"
        self.conf['feedas'].setValue("LISTEN_PORT", str(port))

    def getListenPort(self):
        self.ListenPort = int(self.conf['feedas'].getValue("LISTEN_PORT"))
        return self.ListenPort

    def setMoniterPort(self,port):
        self.MoniterPort=port
        self.conf['feedas'].setValue("AM_PORT", str(port))

    #用于调用使用other port list的函数
    #相当于新增端口函数,注册在这里
    def deal_other_port(self):
        ubport = self.getOtherPortList()[0]
        self.setFeedAsUbMonitorPort(ubport)

    #其他新增端口,类似于此函数,取otherport list下一个元素

    def getMoniterPort(self):
        self.MoniterPort = int(self.conf['feedas'].getValue("AM_PORT"))
        return self.MoniterPort

    def setFeedAsUbMonitorPort(self,port):
        """set moniter port """
        self.FeedAsUbMonitorPort=port
        self.conf['feedas_ub_monitor'].setValue("ubmonitor_socket_port", str(port))

    def getFeedAsUbMonitorPort(self):
        """get monitor port num"""
        self.FeedAsUbMonitorPort = int(self.conf['feedas_ub_monitor'].getValue("ubmonitor_socket_port"))
        return self.FeedAsUbMonitorPort

    def setLvlPort(self, modname, port):
        flag = 0
        ubc_conf = file(self.path+"conf/ubc.conf")
        ubc_conf_tmp = file(self.path+"conf/ubc.conf.bak","w")
        for line in ubc_conf:
            if flag:
                ma = re.match("Port\s*:\s*(\d+)", line)
                if ma:
                    ubc_conf_tmp.write("Port : "+str(port)+"\n")
                    flag = 0
                    continue
            ma = re.match("Name\s*:\s*(\w+)", line)
            if ma:
                if ma.group(1) == modname:
                    flag = 1
            ubc_conf_tmp.write(line)
        ubc_conf.close()
        ubc_conf_tmp.close()
        os.system("mv "+self.path+"conf/ubc.conf.bak " + self.path+"conf/ubc.conf")


    def setLvlPort_Common(self, modname, confname,port):
        flag = 0
        ubc_conf = file(self.path+confname)
        ubc_conf_tmp = file(self.path+confname+".bak","w")
        for line in ubc_conf:
            if flag:
                ma = re.match("Port\s*:\s*(\d+)", line)
                if ma:
                    ubc_conf_tmp.write("Port : "+str(port)+"\n")
                    flag = 0
                    continue
            ma = re.match("Name\s*:\s*(\w+)", line)
            if ma:
                if ma.group(1) == modname:
                    flag = 1
            ubc_conf_tmp.write(line)
        ubc_conf.close()
        ubc_conf_tmp.close()
        os.system("mv "+self.path+confname+".bak " + self.path+confname)

    def waiteReload(self, timeout=200):
        """探测是否发生了一次reload"""
        findCount = 0
        pos = 0
        return True
        while timeout>0:
            timeout -= 1
            if os.path.exists(self.path+"/log/feedas.log.wf"):
                logfile = file(self.path+"/log/feedas.log.wf")
                if pos==0:
                    logfile.seek(0, os.SEEK_END)
                    pos = logfile.tell()
                else:
                    logfile.seek(pos, os.SEEK_SET)
                mytime.sleep(0.1)
                lines = logfile.readlines()
                pos = logfile.tell()
                logfile.close()
                for line in lines:
                    if line.find("[CTS] feedas reload finished.")>=0:
                        findCount+=1
                        if findCount>=2:
                            return True
            else:
                mytime.sleep(0.1)
        raise FeedAsModuleError,"reload timeout, maybe the system is full load"

    def setFatalFile(self,values,file_name="fatal.txt"):
        fp=open(self.env_path+"/"+file_name,"w")
        i = 0
        for value in values:
            if i != 0:
                fp.write("\n")
            fp.writelines(value)
            i = 1
        fp.close()

    def setConfValue(self, conf_name, key, value):
        if not self.rollbackdict.has_key(self.conf[conf_name]):
            self.conf[conf_name].backup()
            self.rollbackdict[self.conf[conf_name]] = 1
        self.conf[conf_name].setValue(key, value)
        self.conf_sets[key] = value
        self.conf[conf_name].touch()

    def InsertConfLine(self, conf_name, line, line_num):
        if not self.rollbackdict.has_key(self.conf[conf_name]):
            self.conf[conf_name].backup()
            self.rollbackdict[self.conf[conf_name]] = 1
        self.conf[conf_name].InsertLine(line, line_num)
        self.conf[conf_name].touch()

    def ModifyConfLine(self, conf_name, line, line_num):
        if not self.rollbackdict.has_key(self.conf[conf_name]):
            self.conf[conf_name].backup()
            self.rollbackdict[self.conf[conf_name]] = 1
        self.conf[conf_name].ModifyLine(line, line_num)
        self.conf[conf_name].touch()

    def ModifyConfByCfmod(self, conf_name, key, value):
        if not self.rollbackdict.has_key(self.conf[conf_name]):
            self.conf[conf_name].backup()
            self.rollbackdict[self.conf[conf_name]] = 1
        self.conf[conf_name].ModifyByCfmod(key, value)
        self.conf[conf_name].touch()

    def InsertConfByCfmod(self, conf_name, key, value=""):
        if not self.rollbackdict.has_key(self.conf[conf_name]):
            self.conf[conf_name].backup()
            self.rollbackdict[self.conf[conf_name]] = 1
        self.conf[conf_name].InsertByCfmod(key, value)
        self.conf[conf_name].touch()

    def DeleteConfByCfmod(self, conf_name, key):
        if not self.rollbackdict.has_key(self.conf[conf_name]):
            self.conf[conf_name].backup()
            self.rollbackdict[self.conf[conf_name]] = 1
        self.conf[conf_name].DeleteByCfmod(key)
        self.conf[conf_name].touch()

    def setConfKeyValue(self, conf_name, key, new_key, value=None):
        if not self.rollbackdict.has_key(self.conf[conf_name]):
            self.conf[conf_name].backup()
            self.rollbackdict[self.conf[conf_name]] = 1
        self.conf[conf_name].setKeyValue(key, new_key, value)
        self.conf[conf_name].touch()

    def addConfValue(self, conf_name, key, value):
        if not self.rollbackdict.has_key(self.conf[conf_name]):
            self.conf[conf_name].backup()
            self.rollbackdict[self.conf[conf_name]] = 1
        self.conf[conf_name].addKeyValue(key, value)
        self.conf_sets[key] = value
        self.conf[conf_name].touch()

    def setConfsValue(self, conf_name, **confdict):
        if not self.rollbackdict.has_key(self.conf[conf_name]):
            self.conf[conf_name].backup()
            self.rollbackdict[self.conf[conf_name]] = 1
        for key in confdict.keys():
            self.conf_sets[key] = confdict[key]
            self.conf[conf_name].setValue(key, confdict[key])
            self.conf[conf_name].touch()

    # e.g.
    # confdict = {'exp[44].src_rank_rule': "160@1", 'exp[44].select_exp': 2}
    # update: cfmod("wise_nst_info", 'u', **confdict) or cfmod("wise_nst_info", **confdict)
    # delete: cfmod("wise_nst_info", 'd', **confdict)
    # insert: cfmod("wise_nst_info", 'i', **confict)
    # 这个函数没用，本地ok，但cts_ctp会失败，怀疑集群上没有cfmod.
    def cfmod(self, conf_name, action='u', **confdict):
        if not self.rollbackdict.has_key(self.conf[conf_name]):
            self.conf[conf_name].backup()
            self.rollbackdict[self.conf[conf_name]] = 1
        for key in confdict.keys():
            self.conf_sets[key] = confdict[key]
            self.conf[conf_name].cfmod(key, confdict[key], action)
            self.conf[conf_name].touch()

    def getConfValue(self, conf_name, key):
        return self.conf[conf_name].getValue(key)

    def setGflag(self, gflag, state="yes"):
        flagfile = file(self.path+"/conf/gflags.conf")
        if not self.rollbackdict.has_key("gflag"):
            os.system("cp -f "+self.path+"/conf/gflags.conf " + self.path+"/conf/gflags.conf.ctsbak")
        flagnew = file(self.path+"/conf/gflags.conf.bak", "w")
        flag_new = True
        for line in flagfile:
            if re.match("^\s*$",line) or re.match("^\s*#",line):
                flagnew.write(line)
                continue
            ma = re.match("\-\-(no)?(\S+)",line)
            if ma:
                if ma.group(2) == gflag:
                    flag_new = False
                    if state=="yes":
                        flagnew.write("--"+gflag+"\n")
                    else:
                        flagnew.write("--no"+gflag+"\n")
                    continue
            else:
                raise FeedAsModuleError,line+"!error"
            flagnew.write(line)
        if flag_new == True:
            if state=="yes":
                flagnew.write("--"+gflag+"\n")
            else:
                flagnew.write("--no"+gflag+"\n")
        flagfile.close()
        flagnew.close()
        os.system("mv "+self.path+"/conf/gflags.conf.bak " + self.path+"/conf/gflags.conf")
        self.rollbackdict['gflag'] = 1
        return True

    def isGflagOn(self, gflag):
        flagfile = file(self.path + "/conf/gflags.conf")
        for line in flagfile:
            if re.match("^\s*$", line) or re.match("^\s*#", line):
                continue
            ma = re.match("--(no)?(\w+)",line)
            if ma:
                if ma.group(1) == None and ma.group(2) == gflag:
                    flagfile.close()
                    return True
            else:
                raise FeedAsModuleError, "!error gflag"
        flagfile.close()
        return False

    def isSwitchOn(self, switch):
        # 判断switch是否打开，若switch不存在返回False即默认关闭
        switchfile = file(self.path + "/conf/switches.conf")
        searchline = "DYNC_" + switch + "\s*:\s*(\d)"
        for line in switchfile:
            if re.match("^\s*$", line) or re.match("^\s*#", line):
                continue
            ma = re.match(searchline, line)
            if ma:
                return bool(int(ma.group(1)))
        return False

    def clearLog(self):
        self.clearWf()
        self.clearNotice()
        self.clearFatal()
        self.fete_trace_request_log.clear()
        self.fete_trace_response_log.clear()

    def clearWf(self):
        self.wf_log.clear()

    def clearFatal(self):
        self.fatal_log.clear()

    def clearNotice(self):
        self.nt_log.clear()

    def recover(self):
        for temp in self.rollbackdict.keys():
            if temp=="gflag" and os.path.exists(self.path+"conf/gflags.conf.ctsbak"):
                os.system("mv -f "+self.path+"/conf/gflags.conf.ctsbak " + self.path+"/conf/gflags.conf")
                continue
            temp.recover()
            if temp == self.conf['feedas']:
                self.conf['feedas'].setValue("LISTEN_PORT", str(self.ListenPort))
            if temp == self.conf['feedas_ub_monitor']:
                self.conf['feedas_ub_monitor'].setValue("ubmonitor_socket_port", str(self.FeedAsUbMonitorPort))
            if temp == self.conf['feedas']:
                self.conf['feedas'].setValue("AM_PORT", str(self.MoniterPort))
            #if temp == self.conf['ranker_connection']:
             #   self.setrankerconnection(self.conf['ranker'].getValue("LISTEN_PORT"))

        self.rollbackdict = {}

    def bakupconf(self):
        self.caseTearDown()
        os.system("cp -prf "+self.path + "/conf " + self.path+"/conf.ctsbak")

    def bakupDict(self):
        for root, dirs, files in os.walk(self.path +"./data"):
            for file in files:
                bak_str = os.path.join(root, file)
                if bak_str.endswith(".databak"):
                    des_str = bak_str.replace(".databak", "")
                    os.system("mv " + bak_str + " " + des_str)

    def caseTearDown(self):
        """@summary:case级别的回滚，只支持mixer conf的回滚"""
        if os.path.exists(self.path+"/conf.ctsbak"):
            self.getListenPort()
            self.getMoniterPort()
            self.getFeedAsUbMonitorPort()
            os.system("rm -rf "+self.path+"/conf")
            os.system("mv  "+self.path+"/conf.ctsbak " + self.path+"/conf")
            self.setconnection()
            #self.conf['feedas'].setValue("LISTEN_PORT", str(self.ListenPort))
            #self.conf['feedas_ub_monitor'].setValue("ubmonitor_socket_port", str(self.FeedAsUbMonitorPort))
            #self.conf['feedas'].setValue("AM_PORT", str(self.MoniterPort))
            #self.setrankerconnection(self.conf['ranker'].getValue("LISTEN_PORT"))
    # 重载词表设置接口
    def setReloadFile(self, class_name, class_object):
        if issubclass(class_name, CommonDictFile) or issubclass(class_name, Level2Dict):
            self.reload_file[class_name] = class_name()
            self.reload_file[class_name].loadFromObj(class_object)
            self.reload_file[class_name].saveToFile(self.path+self.reload_file[class_name].file_path)

            if not self.rollbackdict.has_key(self.reload_file[class_name]):
                self.rollbackdict[self.reload_file[class_name]] = 1
        else:
            raise FeedAsModuleError, "reload file class is not existent"

    # 词表设置接口
    def setLoadFile(self, class_name, class_object):
        if issubclass(class_name, CommonDictFile):
            self.reload_file[class_name] = class_name()
            self.reload_file[class_name].loadFromObj(class_object)
            self.reload_file[class_name].saveToFile(self.path+self.reload_file[class_name].file_path)
            if not self.rollbackdict.has_key(self.reload_file[class_name]):
                self.rollbackdict[self.reload_file[class_name]] = 1
        else:
            raise FeedAsModuleError, "reload file class is not existent"

    def checkConfReload(self):
        for key in self.conf_sets.keys():
            xtslog.diagnose("check conf:[ %s = %s]",key,self.conf_sets[key])
            string = xtssystem("grep \"%s =\" %s"%(key,self.path+"/log/feedas.log.wf"), output=True)[1]
            xtslog.diagnose("%s",string)
        string = xtssystem("grep \"FATAL\" %s"%(self.path+"/log/feedas.log.wf"), output=True)[1]
        xtslog.diagnose("check FATAL:[ %s ]",string)

