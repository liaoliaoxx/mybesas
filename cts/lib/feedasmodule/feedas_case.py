# -*- coding: gbk -*-
"""
@author: songyunjiao
@copyright: Baidu Inc
@date: 2016.04.10
"""
#im的control
from control.globals import Global
from control.plugin.imcase import *
#模块的lib
from lib.feedasmodule.feedas_component import FeedAsComp
from lib.feedasmodule.feedas_checker import Checker
from lib.feedasmodule.feedas_module import FeedAsModule
from lib.feedasmodule.feedas_collector import FeedAsCollector


class FeedAsCase(ImCase):
    """
    AS Case base class
    """
    OWNER = "songyunjiao"
    #放日志的路径
    logpath = ""
    def __init__(self):
        super(FeedAsCase, self).__init__()
        self.mp = FeedAsPlugin()
        self._can_check = False
        FeedAsCollector.case_function_wrapper(self)

    def tearDownTestCase(self): 
        """
        py level tearDwon
        所有test结束后，回滚feedas整个conf目录，并停止所有模块
        """
        self.t.caseTearDown()
        self.t.stopAll()

    def stopall(self):
        """stop"""
        self.mp.stop_env()

    def tearDown(self):
        """
        test level tearDown
        单个case执行完毕后，AS的conf&gflags&data
        """
        self.t.recover()
        self.t.stopAll()

    def common_check(self):
        """test level common_check"""
        if not self._can_check:
            return
        self._can_check = False
        if self.t.checker.checkEndlessLoop() == True:
            xtslog.error("Endless loop in case")
            raise Exception("found endless loop")

    def sleeptill_reload(self):
        """test level sleeptill_reload"""
        self.t.feedas.waiteReload()
        self._can_check = True

    def clearFailCase(self):
        """clearFailCase"""
        cmd_str = "rm -f fail_case/" + os.path.basename(self.name)
        os.system(cmd_str)
            

class FeedAsPlugin(ImPlugin):
    """Feed AS Plugin"""
    def getModule(self, thread_no=0):
        """get FeedAsModule instance"""
        self.m = FeedAsModule(thread_no=thread_no)
        return self.m
    
    def isGflagOn(self, gflag):
        """isGflagOn"""
        return self.m.feedas.isGflagOn(gflag)

    def clearRollback(self):
        """clear rollbace"""
        self.m.feedas.rollbackdict={}

    def startall(self):
        """case启动框架会自行执行"""
        # 我们模块都在case中自行控制，这里不做处理
        self.m.start()
        pass

    def benchmark_env(self):
        """benchmark_env"""
        xtslog.info("Benchmark Module Environment")

    def startup_env(self):
        """startup_env"""
        xtslog.info("Startup Module Environment")

    def clean_env(self):
        """clean_env"""
        self.m.tearDownTestdcase()
        xtslog.info("clean Module Environment")

    def clean_error(self):
        """clean_error"""
        #xtslog.info("Clean Module Errors")
        pass

    def common_check(self, acase):
        """
        @summary: 通用检查
        @param acase: ReloadCase对象
        """
        xtslog.debug("common check result")
        super(FeedAsPlugin, self).common_check(acase)
        acase.common_check()

    def diagnose_error(self):
        """
        @summary: 输出错误的诊断信息
        """
        pass
        # 进程信息
        #string = xtssystem("pstree $USER | grep -v ^$ | grep -v sendmail", output=True)[1]
        #xtslog.diagnose("Running Processes:\n%s", string)

        # 机器信息            
        #hostip = xtssystem("hostname -i", output=True)[1]
        #hostip = hostip.rstrip("\n")

        # 端口信息
        #string = xtssystem("netstat -an | egrep ':6[0-5][0-9]{3} .*:'", output=True)[1]
        #xtslog.diagnose("Using Ports: (Host Ip is %s)\n%s", hostip, string)

    def bak_failed_env(self, failcase):
        """
        @summary: 保存fail环境
        @param relpath: 相对路径
        """
        if isinstance(failcase, instancemethod):
            case_name = failcase.__name__
        elif isinstance(failcase, FeedAsCase):
            case_name = failcase.__class__.__name__
        else:
            case_name = "unkonwtype"
        cmd_str = "mkdir -p fail_env/" + case_name + ";"
        if self.m.env_num == 0:
            run_path = "run_env/*"
        else:
            run_path = "run_env/" + str(self.m.env_num) + "/*"
        cmd_str = "mkdir -p fail_env/" + case_name + "; cp -r " + \
        run_path + " fail_env/" + case_name
        os.system(cmd_str)
