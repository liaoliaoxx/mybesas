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

class FeedAsRedisStubData(object):
    """ data of redis stub. edit data directly"""
    data = dict()

    def __init__(self, env_num=0):
        # default data is same as the package list in the default imcs stub response
        self.data = {"redis_item": [{"timestamp": 1543155874530910,
            "idea_id": [111], "unit_id": [111]}]}
        self.redis_key = ""
        self.env_path = Global.env_path
        if str(env_num) != '0':
            self.env_path = Global.env_path + "/" + str(env_num)
        self.path = self.env_path + "/feedas/redis_stub/"

    def loadFromObj(self, obj):
        """load from given FeedAsRedisStubData obj"""
        self.data = dict(obj.data)

    def toString(self):
        """将文件内容转换为字符串输出，返回文件内容字符串"""
        return "SET\t" + self.redis_key + "\t" + json.dumps(self.data, \
                ensure_ascii=False, encoding='gbk').encode('gbk')

    def toIncrString(self):
        """将文件内容转换为字符串输出，返回文件内容字符串"""
        return "INCR\t" + self.redis_key

    def saveToFile(self, path):
        """将桩数据保存至文件"""
        #self.path = path
        try:
            savefile = file(path, "w")
        except:
            raise FeedAsModuleError, path + "保存路径不存在"
        savefile.write(self.toString())
        savefile.close()
        return True

    def saveIncrToFile(self, path):
        """将桩数据保存至文件"""
        #self.path = path
        try:
            savefile = file(path, "w")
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
        return "SET_ZHUIDA\t" + self.redis_key + "\t" + json.dumps(self.data, \
                ensure_ascii=False, encoding='gbk').encode('gbk')

    def toRealtimeQueryString(self):
        """将文件内容转换为字符串输出，返回文件内容字符串"""
        return "SET_REALTIME_QUERY\t" + self.redis_key + "\t" + json.dumps(self.data, \
                ensure_ascii=False, encoding='gbk').encode('gbk')

    def toUmsString(self):
        """将文件内容转换为字符串输出，返回文件内容字符串"""
        return "SET_UMS\t" + self.redis_key + "\t" + json.dumps(self.data, \
                ensure_ascii=False, encoding='gbk').encode('gbk')

    def toQcacheString(self):
        """将文件内容转换为字符串输出，返回文件内容字符串"""
        return "SET_QCACHE\t" + self.redis_key + "\t" + json.dumps(self.data, \
                ensure_ascii=False, encoding='gbk').encode('gbk')

    def toPredictorCacheString(self):
        """将文件内容转换为字符串输出，返回文件内容字符串"""
        return "SET_PREDICTOR_CACHE\t" + self.redis_key + "\t" + json.dumps(self.data, \
                ensure_ascii=False, encoding='gbk').encode('gbk')

    def toOneClickLiftString(self):
        """将文件内容转换为字符串输出，返回文件内容字符串"""
        return "SET_ONE_CLICK_LIFT\t" + self.redis_key + "\t" + self.data
    
    def toAutobidString(self):
        """将文件内容转换为字符串输出，返回文件内容字符串"""
        return "SET_AUTOBID\t" + self.redis_key + "\t" + self.data

    def toRealtimeControlString(self):
        """将文件内容转换为字符串输出，返回文件内容字符串"""
        return "SET_REALTIME_CONTROL\t" + self.redis_key + "\t" + json.dumps(self.data, \
                ensure_ascii=False, encoding='gbk').encode('gbk')
    
    def saveQcacheToFile(self, path):
        """将桩数据保存至文件"""
        #self.path = path
        try:
            savefile = file(path, "w")
        except:
            raise FeedAsModuleError, path + "保存路径不存在"
        savefile.write(self.toQcacheString())
        savefile.close()
        return True

    def savePredictorCacheToFile(self, path):
        """将桩数据保存至文件"""
        #self.path = path
        try:
            savefile = file(path, "w")
        except:
            raise FeedAsModuleError(path + "保存路径不存在")
        savefile.write(self.toPredictorCacheString())
        savefile.close()
        return True

    def saveUmsToFile(self, path):
        """将桩数据保存至文件"""
        #self.path = path
        try:
            savefile = file(path, "w")
        except:
            raise FeedAsModuleError, path + "保存路径不存在"
        savefile.write(self.toUmsString())
        savefile.close()
        return True

    def saveDetailPageToFile(self, path):
        """将桩数据保存至文件"""
        #self.path = path
        try:
            savefile = file(path, "w")
        except:
            raise FeedAsModuleError, path + "保存路径不存在"
        savefile.write(self.toDetailPageString())
        savefile.close()
        return True

    def saveZhuidaToFile(self, path):
        """桩数据保存至文件"""
        #self.path = path
        try:
            savefile = file(path, "w")
        except:
            raise FeedAsModuleError(path + "保存路径不存在")
        savefile.write(self.toZhuidaString())
        savefile.close()
        return True

    def saveRealtimeQueryToFile(self, path):
        """将桩数据保存至文件"""
        # self.path = path
        try:
            savefile = file(path, "w")
        except:
            raise FeedAsModuleError(path + "保存路径不存在")
        savefile.write(self.toRealtimeQueryString())
        savefile.close()
        return True

    def saveStringToFile(self, path):
        """将桩数据保存至文件"""
        #self.path = path
        try:
            savefile = file(path, "w")
        except:
            raise FeedAsModuleError, path + "保存路径不存在"
        savefile.write("SET_STRING\t" + self.redis_key + "\t" + json.dumps(self.data, \
                ensure_ascii=False, encoding='gbk').encode('gbk'))
        savefile.close()
        return True

    def saveOneClickLiftToFile(self, path):
        """将桩数据保存至文件"""
        #self.path = path
        try:
            savefile = file(path, "w")
        except:
            raise FeedAsModuleError(path + "保存路径不存在")
        savefile.write(self.toOneClickLiftString() + '\n')
        savefile.close()
        return True
 
    def saveAutobidToFile(self, path):
        """将桩数据保存至文件"""
        #self.path = path
        try:
            savefile = file(path, "w")
        except:
            raise FeedAsModuleError(path + "保存路径不存在")
        savefile.write(self.toAutobidString() + '\n')
        savefile.close()
        return True

    def saveRealtimeControlToFile(self, path):
        """将桩数据保存至文件"""
        # self.path = path
        try:
            savefile = file(path, "w")
        except:
            raise FeedAsModuleError(path + "保存路径不存在")
        savefile.write(self.toRealtimeControlString())
        savefile.close()
        return True
 
    def setData(self, redis_key, data):
        """set redis data"""
        self.data = dict(data)
        self.redis_key = redis_key
        self.saveToFile(self.path + "/data/data.txt")
        #path = "run_env/feedas/redis_stub"
        cmd_str = "cd %s && ./client_redis_stub && cd -" % self.path
        os.system(cmd_str)
    
    def setQcacheData(self, redis_key, data):
        """set redis data"""
        self.data = dict(data)
        print self.data
        self.redis_key = redis_key
        self.saveQcacheToFile(self.path + "/data/data.txt")
        cmd_str = "cd %s && ./client_redis_stub && cd -" % self.path
        os.system(cmd_str)

    def setPredictorCacheData(self, redis_key, data):
        """set pcache redis data"""
        self.data = dict(data)
        print self.data
        self.redis_key = redis_key
        self.savePredictorCacheToFile(self.path + "/data/data.txt")
        cmd_str = "cd %s && ./client_redis_stub && cd -" % self.path
        os.system(cmd_str)

    def setIncrData(self, redis_key):
        """set redis data"""
        self.redis_key = redis_key
        self.saveIncrToFile(self.path + "/data/data.txt")
        #path = "run_env/feedas/redis_stub"
        cmd_str = "cd %s && ./client_redis_stub && cd -" % self.path
        os.system(cmd_str)

    def setStringData(self, key, data):
        """set redis data"""
        self.data = dict(data)
        self.redis_key = key
        self.saveStringToFile(self.path + "/data/data.txt")
        #path = "run_env/feedas/redis_stub"
        cmd_str = "cd %s && ./client_redis_stub && cd -" % self.path
        os.system(cmd_str)

    def setUmsData(self, redis_key, data):
        """set redis data"""
        self.data = dict(data)
        self.redis_key = redis_key
        self.saveUmsToFile(self.path + "/data/data.txt")
        #path = "run_env/feedas/redis_stub"
        cmd_str = "cd %s && ./client_redis_stub && cd -" % self.path
        os.system(cmd_str)

    def setDetailPageData(self, redis_key, data):
        """set redis data"""
        self.data = dict(data)
        self.redis_key = redis_key
        self.saveDetailPageToFile(self.path + "/data/data.txt")
        #path = "run_env/feedas/redis_stub"
        cmd_str = "cd %s && ./client_redis_stub && cd -" % self.path
        os.system(cmd_str)

    def setZhuidaData(self, redis_key, data):
        """set redis data"""
        self.data = dict(data)
        self.redis_key = redis_key
        self.saveZhuidaToFile(self.path + "/data/data.txt")
        #path = "run_env/feedas/redis_stub"
        cmd_str = "cd %s && ./client_redis_stub && cd -" % self.path
        os.system(cmd_str)

    def setRealtimeQuerydaData(self, redis_key, data):
        """set redis data"""
        self.data = dict(data)
        self.redis_key = redis_key
        self.saveRealtimeQueryToFile(self.path + "/data/data.txt")
        #path = "run_env/feedas/redis_stub"
        cmd_str = "cd %s && ./client_redis_stub && cd -" % self.path
        os.system(cmd_str)

    def setOneClickLiftData(self, redis_key, data):
        """set redis data"""
        self.data = data
        self.redis_key = redis_key
        self.saveOneClickLiftToFile(self.path + "/data/data.txt")
        #path = "run_env/feedas/redis_stub"
        cmd_str = "cd %s && ./client_redis_stub && cd -" % self.path
        os.system(cmd_str)

    def setAutobidData(self, redis_key, data):
        """set redis data"""
        self.data = data
        self.redis_key = redis_key
        self.saveAutobidToFile(self.path + "/data/data.txt")
        #path = "run_env/feedas/redis_stub"
        cmd_str = "cd %s && ./client_redis_stub && cd -" % self.path
        os.system(cmd_str)

    def saveRealtimeControlData(self, redis_key, data):
        """set redis data"""
        self.data = data
        self.redis_key = redis_key
        self.saveRealtimeControlToFile(self.path + "/data/data.txt")
        #path = "run_env/feedas/redis_stub"
        cmd_str = "cd %s && ./client_redis_stub && cd -" % self.path
        os.system(cmd_str)

class RedisStub(ServerComponent):
    """ redis stub"""

    def __init__(self, thread_no, env_path, name, env_num=0, conf_path="", path=""):    
        """init"""
        ServerComponent.__init__(self)
        self.name = name
        self.env_path = env_path
        self.env_num = env_num
        self.path = path
        if self.path == "":
            self.path = self.env_path + "/feedas/redis_stub/"
        self.ls_path = self.env_path + "/feedas/ls_redis_stub/"
        self.redis_stub_conf = UlConf(self, 'redis_stub.conf',
                path = self.path + "/conf/redis_stub.conf", env_num = self.env_num)
        self.ls_redis_stub_conf = UlConf(self, 'redis_stub.conf',
                path = self.ls_path + "/conf/redis_stub.conf", env_num = self.env_num)
        self.redis_conf = '/conf/redis.conf' #redis stub server conf
        self.arguments = "./conf/redis.conf"
        self.stubdata_path = self.path + "/data/data.txt"

        self.stubdata_base = FeedAsRedisStubData()
        self.stubdata = FeedAsRedisStubData()
        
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
        self.ls_redis_stub_conf.setValue("server_port", str(self.ListenPort))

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
    data = FeedAsRedisStubData()
    data.saveToFile('./data/data.txt')

