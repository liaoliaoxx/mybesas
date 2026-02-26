#!/usr/bin/env python
# -*- coding:gbk -*-
""" meta_info stub """
import os
import sys
import time
import json
import copy
from lib.commonlib.component.basecomponent import *
from lib.commonlib.componentlib.basecomponentlib import *
from lib.feedasmodule.feedas_common import *
from lib.commonlib.ServerComponent import *

class FeedAsMetaInfoStubData(object):
    """ data of meta_info stub. edit data directly"""
    data = dict()

    def __init__(self):
        # default data is same as the package list in the default imcs stub response
        self.data = {"errno":0,"error":"success","data":[{"nid":"test_nid","news_category":"test_news_category","news_sub_category":"test_news_sub_category","news_attention":{"attention1":111,"attention2":222,"attention3":333,"attention4":444},"title":"test_title","mthid":"test_mthid","site_name":"test_site_name","news_category_v1":"test_news_category_v1","news_category_v2":"test_news_category_v2","news_sub_category_v1":"test_news_sub_category_v1","news_sub_category_v2":"test_news_sub_category_v2"}]}

    def loadFromObj(self, obj):
        """load from given FeedAsMetaInfoStubData obj"""
        self.data = dict(obj.data)

    def toString(self):
        """将文件内容转换为字符串输出，返回文件内容字符串"""
        return json.dumps(self.data, ensure_ascii=False, encoding='gbk').encode('gbk')

    def saveToFile(self, path):
        """将桩数据保存至文件"""
        self.path = path
        try:
            savefile = file(path, "w")
        except:
            raise FeedAsModuleError, path + "保存路径不存在"
        savefile.write(self.toString())
        savefile.close()
        return True
    
    def setData(self, data):
        """set meta_info data"""
        self.data = dict(data)
        return True


class MetaInfoStub(ServerComponent):
    """ meta_info stub"""

    def __init__(self, thread_no, env_path, name, env_num=0, conf_path="", path=""):    
        """init"""
        ServerComponent.__init__(self)
        self.name = name
        self.env_path = env_path
        self.env_num = env_num
        self.path = path
        if self.path == "":
            self.path = self.env_path + "/feedas/meta_info_stub/"
        self.stub_conf = UlConf(self, 'meta_info_stub.conf',
                path = self.path + "/conf/meta_info_stub.conf", env_num = self.env_num)
        self.stubdata_path = self.path + "./conf/response.dat"
        self.stubdata_base = FeedAsMetaInfoStubData()
        self.stubdata = FeedAsMetaInfoStubData()
        self.stubdata.saveToFile(self.stubdata_path)

    def setMetaInfoData(self, stubdata):
        """set meta_info data"""
        self.stubdata.loadFromObj(stubdata)
        self.stubdata.saveToFile(self.stubdata_path)

    def setListenPort(self, port):
        """set listen port"""
        self.ListenPort = port 
        self.stub_conf.setValue("server_port", str(self.ListenPort))

    def getListenPort(self):
        """get listen port"""
        if self.ListenPort == 0:
            self.ListenPort = int(self.stub_conf.getValue("server_port"))
        return self.ListenPort

    def getPort(self):
        """get port"""
        return self.port

    def recover(self):
        """recover"""
        self.stubdata.loadFromObj(self.stubdata_base)
        self.stubdata.saveToFile(self.stubdata_path)

if __name__ == "__main__":
    data = FeedAsMetaInfoStubData()
    data.saveToFile('./conf/response.dat')

