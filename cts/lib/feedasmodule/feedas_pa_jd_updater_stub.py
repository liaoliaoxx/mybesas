# -*- coding:gbk -*-
"""
@author: huliping01
@copyright: Baidu Inc
@date: 2020.08.07
"""

import os
import sys
import time
import json

from lib.feedasmodule.feedas_common import *
from lib.commonlib.ServerComponent import *
from lib.commonlib.filelistutil import revertlist
from lib.commonlib.imubconf import *
from lib.commonlib.componentlib.basecomponentlib import *

class PaJdUpdaterStub(ServerComponent):
    """
    PaJdUpdaterStub
    """
    def __init__(self, thread_no, env_path, name, env_num=0, conf_path="", path=""):
    # def __init__(self, env_path, name, path="", env_num=0):
        ServerComponent.__init__(self)
        self.env_path = env_path
        self.name = name
        self.path = path
        self.host_info={}
        self.env_num = env_num
        if self.path == "":
            self.path = self.env_path + "/feedas/pa_jd_updater_stub/"
        self.conf_mapperstub = UlConf(self, 'stub.conf', path=self.path + "/conf/stub.conf", env_num = self.env_num)
        self.arguments = " >/dev/null 2>&1"

    def setListenPort(self, port):
        """
        setListenPort
        """
        self.ListenPort = port
        self.conf_mapperstub.setValue("port", str(self.ListenPort))
    
    def getListenPort(self):
        """
        getListenPort
        """
        if self.ListenPort == 0:
            self.ListenPort = self.conf_mapperstub.getValue("port")
        return self.ListenPort

    def getPort(self):
        """
        getPort
        """
        return self.port

    def recover(self):
        """
        recover
        """
        pass

