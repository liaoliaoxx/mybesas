#!/usr/bin/env python
# -*- coding:gbk -*-
""" redis stub """
import os
import sys
import time
import json
import copy
from control.globals import Global
from lib.commonlib.component.basecomponent import *
from lib.commonlib.componentlib.basecomponentlib import *
from lib.feedasmodule.feedas_common import *
from lib.commonlib.ServerComponent import *

class FeedAsLSRedisStubData(object):
    """ data of redis stub. edit data directly"""

    def __init__(self, env_num=0):
        # default data is same as the package list in the default imcs stub response
        data = dict()
        self.env_path = Global.env_path
        if str(env_num) != '0':
            self.env_path = Global.env_path + "/" + str(env_num)
        self.data = {"cache_adv_list": [{"ideaid": 1543155874530910,
            "matchtype": 0, "winfoid": 111, "bucket": 123, "orig_ctrq": 1, "orig_roiq": 2}]}
        self.redis_key = ""

    def loadFromObj(self, obj):
        """load from given FeedAsLSRedisStubData obj"""
        self.data = dict(obj.data)

    def toString(self):
        """将文件内容转换为字符串输出，返回文件内容字符串"""
        return "SET\t" + self.redis_key + "\t" + json.dumps(self.data, \
                ensure_ascii=False, encoding='gbk').encode('gbk')

    def toNoresString(self):
        """将文件内容转换为字符串输出，返回文件内容字符串"""
        return "NORESSET\t" + self.redis_key + "\t" + json.dumps(self.data, \
                ensure_ascii=False, encoding='gbk').encode('gbk')

    def toNlString(self):
        """将文件内容转换为字符串输出，返回文件内容字符串"""
        return "NLSET\t" + self.redis_key + "\t" + json.dumps(self.nl_data, \
                ensure_ascii=False, encoding='gbk').encode('gbk')
    
    def toNlcString(self):
        """将文件内容转换为字符串输出，返回文件内容字符串"""
        return "NLCSET\t" + self.redis_key + "\t" + json.dumps(self.nlc_data, \
                ensure_ascii=False, encoding='gbk').encode('gbk')
    
    def toIncrString(self):
        """将文件内容转换为字符串输出，返回文件内容字符串"""
        return "INCRSET\t" + self.redis_key + "\t" + json.dumps(self.nl_data, \
                ensure_ascii=False, encoding='gbk').encode('gbk')

    def saveToFile(self, path, is_nores=False, is_nl=False, is_nlc=False):
        """将桩数据保存至文件"""
        self.path = path
        try:
            savefile = file(path, "w")
        except:
            raise FeedAsModuleError(path + "保存路径不存在")
        if is_nores == True:
            savefile.write(self.toNoresString())
        else:
            if is_nl == True:
                savefile.write(self.toNlString())
            elif is_nlc == True:
                savefile.write(self.toNlcString())
            else:
                savefile.write(self.toString())
        savefile.close()
        return True

    def saveIncrToFile(self, path):
        """ saveIncrToFile """
        self.path = path
        try:
            savefile = file(path, "wa+")
        except:
            raise FeedAsModuleError(path + "保存路径不存在")
        savefile.write(self.toIncrString())
        savefile.close()
        return True
    
    def toDetailPageString(self):
        """将文件内容转换为字符串输出，返回文件内容字符串"""
        return "SET_DETAL_PAGE\t" + self.redis_key + "\t" + json.dumps(self.data, \
                ensure_ascii=False, encoding='gbk').encode('gbk')

    def toZhuidaString(self):
        """将文件内容转换为字符串输出，返回文件内容字符串"""
        return "SET_Zhuida\t" + self.redis_key + "\t" + json.dumps(self.data, \
                ensure_ascii=False, encoding='gbk').encode('gbk')
    
    def toRealtimeQueryString(self):
        """将文件内容转换为字符串输出，返回文件内容字符串"""
        return "SET_REALTIME_QUERY\t" + self.redis_key + "\t" + json.dumps(self.data, \
                ensure_ascii=False, encoding='gbk').encode('gbk')

    def toUmsString(self):
        """将文件内容转换为字符串输出，返回文件内容字符串"""
        return "SET_UMS\t" + self.redis_key + "\t" + json.dumps(self.data, \
                ensure_ascii=False, encoding='gbk').encode('gbk')

    def saveUmsToFile(self, path):
        """将桩数据保存至文件"""
        self.path = path
        try:
            savefile = file(path, "w")
        except:
            raise FeedAsModuleError(path + "保存路径不存在")
        savefile.write(self.toUmsString())
        savefile.close()
        return True

    def saveDetailPageToFile(self, path):
        """将桩数据保存至文件"""
        self.path = path
        try:
            savefile = file(path, "w")
        except:
            raise FeedAsModuleError(path + "保存路径不存在")
        savefile.write(self.toDetailPageString())
        savefile.close()
        return True

    def saveZhuidaToFile(self, path):
        """将桩数据保存至文件"""
        self.path = path
        try:
            savefile = file(path, "w")
        except:
            raise FeedAsModuleError(path + "保存路径不存在")
        savefile.write(self.toZhuidaString())
        savefile.close()
        return True
    
    def saveRealtimeQueryToFile(self, path):
        """将桩数据保存至文件"""
        self.path = path
        try:
            savefile = file(path, "w")
        except:
            raise FeedAsModuleError(path + "保存路径不存在")
        savefile.write(self.toRealtimeQueryString())
        savefile.close()
        return True

    def saveStringToFile(self, path):
        """将桩数据保存至文件"""
        self.path = path
        try:
            savefile = file(path, "w")
        except:
            raise FeedAsModuleError(path + "保存路径不存在")
        savefile.write("SET_STRING\t" + self.redis_key + "\t" + self.data.encode('gbk'))
        savefile.close()
        return True
    
    def setData(self, redis_key, data):
        """set redis data"""
        self.data = dict(data)
        self.redis_key = redis_key
        self.saveToFile(self.env_path + "/feedas/ls_redis_stub/data/data.txt")
        path = self.env_path + "/feedas/ls_redis_stub"
        cmd_str = "cd %s && ./ls_client_redis_stub && cd -" % path
        os.system(cmd_str)

    def setIncrData(self, redis_key, data):
        """ set redis data """
        self.nl_data = data
        self.redis_key = redis_key
        self.saveIncrToFile(self.env_path + "/feedas/ls_redis_stub/data/data.txt")
        path = self.env_path + "/feedas/ls_redis_stub"
        cmd_str = "cd %s && ./ls_client_redis_stub && cd -" % path
        os.system(cmd_str)

    def setNlData(self, redis_key, data):
        """set redis data"""
        self.nl_data = dict(data)
        self.redis_key = redis_key
        self.saveToFile(self.env_path + "/feedas/ls_redis_stub/data/data.txt", False, True)
        path = self.env_path + "/feedas/ls_redis_stub"
        cmd_str = "cd %s && ./ls_client_redis_stub && cd -" % path
        os.system(cmd_str)

    def setNlcData(self, redis_key, data):
        """set redis data"""
        self.nlc_data = dict(data)
        self.redis_key = redis_key
        self.saveToFile(self.env_path + "/feedas/ls_redis_stub/data/data.txt", False, False, True)
        path = self.env_path + "/feedas/ls_redis_stub"
        cmd_str = "cd %s && ./ls_client_redis_stub && cd -" % path
        os.system(cmd_str)

    def setNoresData(self, redis_key, data):
        """set nores redis data"""
        self.data = dict(data)
        self.redis_key = redis_key
        self.saveToFile(self.env_path + "/feedas/ls_redis_stub/data/data.txt", True)
        path = self.env_path + "/feedas/ls_redis_stub"
        cmd_str = "cd %s && ./ls_client_redis_stub && cd -" % path
        os.system(cmd_str)
    
    def setStringData(self, key, data):
        """set redis data"""
        self.data = str(data)
        self.redis_key = key
        self.saveStringToFile(self.env_path + "/feedas/ls_redis_stub/data/data.txt")
        path = self.env_path + "/feedas/ls_redis_stub"
        cmd_str = "cd %s && ./ls_client_redis_stub && cd -" % path
        os.system(cmd_str)

    def setUmsData(self, redis_key, data):
        """set redis data"""
        self.data = dict(data)
        self.redis_key = redis_key
        self.saveUmsToFile(self.env_path + "/feedas/ls_redis_stub/data/data.txt")
        path = self.env_path + "/feedas/ls_redis_stub"
        cmd_str = "cd %s && ./ls_client_redis_stub && cd -" % path
        os.system(cmd_str)

    def setDetailPageData(self, redis_key, data):
        """set redis data"""
        self.data = dict(data)
        self.redis_key = redis_key
        self.saveDetailPageToFile(self.env_path + "/feedas/ls_redis_stub/data/data.txt")
        path = self.env_path + "/feedas/ls_redis_stub"
        cmd_str = "cd %s && ./ls_client_redis_stub && cd -" % path
        os.system(cmd_str)

    def setZhuidaData(self, redis_key, data):
        """set redis data"""
        self.data = dict(data)
        self.redis_key = redis_key
        self.saveZhuidaToFile(self.env_path + "/feedas/ls_redis_stub/data/data.txt")
        path = self.env_path + "/feedas/ls_redis_stub"
        cmd_str = "cd %s && ./ls_client_redis_stub && cd -" % path
        os.system(cmd_str)

    def setRealtimeQuerydaData(self, redis_key, data):
        """set redis data"""
        self.data = dict(data)
        self.redis_key = redis_key
        self.saveRealtimeQueryToFile(self.env_path + "/feedas/ls_redis_stub/data/data.txt")
        path = self.env_path + "/feedas/ls_redis_stub"
        cmd_str = "cd %s && ./ls_client_redis_stub && cd -" % path
        os.system(cmd_str)

class LSRedisStub(ServerComponent):
    """ redis stub"""

    def __init__(self, thread_no, env_path, name, env_num=0, conf_path="", path=""):    
        """init"""
        ServerComponent.__init__(self)
        self.name = name
        self.env_path = env_path
        self.env_num = env_num
        self.path = path
        if self.path == "":
            self.path = self.env_path + "/feedas/ls_redis_stub/"
        self.redis_stub_conf = UlConf(self, 'redis_stub.conf',
                path = self.path + "/conf/redis_stub.conf", env_num = self.env_num)
        self.redis_conf = '/conf/redis.conf' #redis stub server conf
        self.arguments = "./conf/redis.conf"
        self.stubdata_path = self.path + "/data/data.txt"
        self.stubdata_base = FeedAsLSRedisStubData()
        self.stubdata = FeedAsLSRedisStubData()
        self.stubdata.saveToFile(self.stubdata_path)

    def setRedisData(self, stubdata):
        """set redis data"""
        self.stubdata.loadFromObj(stubdata)
        self.stubdata.saveToFile(self.stubdata_path)

    def setListenPort(self, port):
        """set listen port"""
        #redis stub client->server port
        self.ListenPort = port 
        self.redis_stub_conf.setValue("server_port", str(self.ListenPort))

        #redis stub server port
        path = self.path + self.redis_conf
        cmd_str = "export LC_ALL=en_US;sed -i 's/^port.*$/port %s/' %s" % (self.ListenPort, path)
        os.system(cmd_str)

    def getListenPort(self):
        """get listen port"""
        if self.ListenPort == 0:
            self.ListenPort = int(self.redis_stub_conf.getValue("server_port"))
        return self.ListenPort

    def getPort(self):
        """get port"""
        return self.port

    def recover(self):
        """recover"""
        self.stubdata.loadFromObj(self.stubdata_base)
        self.stubdata.saveToFile(self.stubdata_path)

if __name__ == "__main__":
    data = FeedAsLSRedisStubData()
    data.saveToFile('./data/data.txt')

