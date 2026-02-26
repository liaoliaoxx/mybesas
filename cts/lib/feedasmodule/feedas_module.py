# -*- coding: gbk -*-
"""
@author: songyunjiao
@copyright: Baidu Inc
@date: 2016-12-04
@note: feed as module
"""
from control.globals import Global
from lib.feedasmodule.feedas_component import *
from lib.feedasmodule.feedas_tester import FeedAsTester
from lib.feedasmodule.feedas_feedproxystub import FeedProxyStub
from lib.feedasmodule.feedas_adreststub import AdrestStub
from lib.feedasmodule.feedas_rtaserver_stub import RtaServerStub
from lib.feedasmodule.feedas_eyeserver_stub import EyeServerStub
from lib.feedasmodule.feedas_xboxstub import XboxStub
from lib.feedasmodule.feedas_redisstub import RedisStub
from lib.feedasmodule.feedas_new_predictor_stub import NewPredictorStub
from lib.feedasmodule.feedas_checker import Checker
from lib.feedasmodule.feedas_meta_info_stub import MetaInfoStub
from lib.feedasmodule.feedas_intentservice_stub import IntentServiceStub
from lib.feedasmodule.feedas_pa_jd_updater_stub import PaJdUpdaterStub
from lib.feedasmodule.feedas_feedpatstub import FeedpatStub


class FeedAsModule(object):
    """
    feed as 模块测试的 test fixture
    """
    def __init__(self, thread_no=0):
        self.env_path = Global.env_path
        self.env_num = thread_no

        # 注意兼容并发环境
        if thread_no != 0:
            self.env_path = Global.env_path + "/" + str(thread_no)

        # as module component
        self.feedas = FeedAsComp(thread_no, self.env_path, 'feedas')
        self.feedas.setUser(Global.user)
        #self.feedas.setOtherPortNum(1)

        # driver and stubs components
        self.tester = FeedAsTester(thread_no, self.env_path, 'tester') #tester组件
        self.tester.setUser(Global.user)

        self.feedproxystub = FeedProxyStub(thread_no, self.env_path, 'feed_proxy_stub')
        self.feedproxystub.setUser(Global.user)

        self.rtaserverstub = RtaServerStub(thread_no, self.env_path, 'rtaserver_stub')
        self.rtaserverstub.setUser(Global.user)

        self.eyeserverstub = EyeServerStub(thread_no, self.env_path, 'eyeserver_stub')
        self.eyeserverstub.setUser(Global.user)

        self.new_predictor_stub = NewPredictorStub(thread_no, self.env_path, 'new_predictor_stub')
        self.new_predictor_stub.setUser(Global.user)

        self.adreststub = AdrestStub(thread_no, self.env_path, 'adrest_stub')
        self.adreststub.setUser(Global.user)

        self.xboxstub = XboxStub(thread_no, self.env_path, 'xbm_pb_stub')
        self.xboxstub.setUser(Global.user)

        self.redis_stub = RedisStub(thread_no, self.env_path, 'redis_stub')
        self.redis_stub.setUser(Global.user)

        #self.ls_redis_stub = LSRedisStub(thread_no, self.env_path, 'ls_redis_stub')
        #self.ls_redis_stub.setUser(Global.user)

        self.meta_info_stub = MetaInfoStub(thread_no, self.env_path, 'meta_info_stub')
        self.meta_info_stub.setUser(Global.user)

        self.intentservice_stub = IntentServiceStub(thread_no, self.env_path, 'intentservice_stub')
        self.intentservice_stub.setUser(Global.user)

        self.pa_jd_updater_stub = PaJdUpdaterStub(thread_no, self.env_path, 'pa_jd_updater_stub')
        self.pa_jd_updater_stub.setUser(Global.user)

        self.feedpat_stub = FeedpatStub(thread_no, self.env_path, 'feedpat_stub')
        self.feedpat_stub.setUser(Global.user)

        self.tester.addStub(self.feedas)
        self.feedas.addStub(self.feedproxystub)
        self.feedas.addStub(self.rtaserverstub)
        self.feedas.addStub(self.eyeserverstub)
        self.feedas.addStub(self.new_predictor_stub)
        self.feedas.addStub(self.adreststub)
        self.feedas.addStub(self.xboxstub)
        self.feedas.addStub(self.redis_stub)
        self.feedas.addStub(self.meta_info_stub)
        self.feedas.addStub(self.intentservice_stub)
        self.feedas.addStub(self.pa_jd_updater_stub)
        self.feedas.addStub(self.feedpat_stub)

        #checker是一个特殊的组件, 他不是server，只是一个Component
        self.checker = Checker(self.env_path, 'feedas_checker')

    def stop(self):
        """stop"""
        self.feedas.stop()

    def stopAll(self):
        """stopAll"""
        self.tester.stop()
        self.feedas.stop()
        self.feedproxystub.stop()
        self.xboxstub.stop()
        self.new_predictor_stub.stop()
        self.adreststub.stop()
        self.redis_stub.stop()
        self.meta_info_stub.stop()
        self.intentservice_stub.stop()
        self.pa_jd_updater_stub.stop()
        self.feedpat_stub.stop()
        self.rtaserverstub.stop()
        self.eyeserverstub.stop()


    def start(self):
        """start"""
        self.feedas.clearLog()

        if not self.feedproxystub.isPortUsed():
            self.feedproxystub.setListenPort(getFreePort())
        if not self.rtaserverstub.isPortUsed():
            self.rtaserverstub.setListenPort(getFreePort())
        if not self.eyeserverstub.isPortUsed():
            self.eyeserverstub.setListenPort(getFreePort())
        if not self.new_predictor_stub.isPortUsed():
            self.new_predictor_stub.setListenPort(getFreePort())
        if not self.adreststub.isPortUsed():
            self.adreststub.setListenPort(getFreePort())
        if not self.xboxstub.isPortUsed():
            self.xboxstub.setListenPort(getFreePort())
        if not self.redis_stub.isPortUsed():
            self.redis_stub.setListenPort(getFreePort())
        if not self.meta_info_stub.isPortUsed():
            self.meta_info_stub.setListenPort(getFreePort())
        if not self.intentservice_stub.isPortUsed():
            self.intentservice_stub.setListenPort(getFreePort())
        if not self.pa_jd_updater_stub.isPortUsed():
            self.pa_jd_updater_stub.setListenPort(getFreePort())
        if not self.feedpat_stub.isPortUsed():
            self.feedpat_stub.setListenPort(getFreePort())


        self.feedproxystub.start(async=True, recon=False)
        self.xboxstub.start(async=True, recon=False)
        self.rtaserverstub.start(async=True, recon=False)
        self.eyeserverstub.start(async=True, recon=False)
        self.new_predictor_stub.start(async=True, recon=False)
        self.adreststub.start(async=True, recon=False)
        self.redis_stub.start(async=True, recon=False)
        self.meta_info_stub.start(async=True, recon=False)
        self.intentservice_stub.start(async=True, recon=False)
        self.pa_jd_updater_stub.start(async=True, recon=False)
        self.feedpat_stub.start(async=True, recon=False)
        self.feedas.start(async=False, maxwait=90)

        #timeout = 3
        # isStarted 内部有等待时间题 
        #while timeout > 0:
        #    if self.feedas.isStarted(maxwait=20) and self.feedas.is_am_port_started():
        #       break
        #   time.sleep(1)
        #    timeout = timeout - 1
        if not self.feedas.isStarted(maxwait=20):
            xtslog.error("feedas start failed")
            raise Exception("feedas start failed")

    def restart(self):
        """restart"""
        self.stop()
        self.feedas.start()

    def recover(self):
        """recover confs"""
        self.feedas.recover()
        self.tester.recover()
        self.feedproxystub.recover()
        self.xboxstub.recover()
        self.rtaserverstub.recover()
        self.eyeserverstub.recover()
        self.new_predictor_stub.recover()
        self.adreststub.recover()
        self.redis_stub.recover()
        self.meta_info_stub.recover()
        self.intentservice_stub.recover()
        self.pa_jd_updater_stub.recover()
        self.feedpat_stub.recover()

    def bakupTestCase(self):
        """备份conf文件夹"""
        self.feedas.bakupconf()

    def caseTearDown(self):
        """回滚整个文件夹"""
        self.feedas.caseTearDown()
        self.feedas.bakupDict()
        self.feedas.stop()

if __name__ == "__main__":
    am = FeedAsModule(0)
    am.start()
    #print am.as_conf_manager.get_conf_value("ub_mornitor.conf", "ubmonitor_socket_port")
    #am.as_conf_manager.set_conf_value("usergate_connection.conf", "port", "55031")
    #print am.as_conf_manager.get_conf_value("usergate_connection.conf", "port")
