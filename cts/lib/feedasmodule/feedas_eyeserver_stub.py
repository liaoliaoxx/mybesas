""" eyeserver module """
import os
import sys
import time
import json
import copy
from lib.feedasmodule.feedas_common import *
from lib.commonlib.ServerComponent import *
from lib.commonlib.filelistutil import revertlist

class EyeServerStubData(object):
    """eyeserver data"""

    def __init__(self):
        self.interact_res_set = {"items": []}
        self.interact_res_get = {"items": []}

    def setSetRes(self, res):
        """ set interact res """
        self.interact_res_set = res 
        return True

    def setGetRes(self, res):
        """ set interact res """
        self.interact_res_get = res 
        return True

    def loadFromObj(self, obj, type=""):
        """ load from obj"""
        if type == "set" or not type:
            self.interact_res_set = obj.interact_res_set
        if type == "get" or not type:
            self.interact_res_get = obj.interact_res_get

    def toStringSet(self):
        """ file content convert str output """
        return json.dumps(self.interact_res_set, ensure_ascii=False, encoding='gbk').encode('gbk') + "\n"

    def toStringGet(self):
        """ file content convert str output """
        return json.dumps(self.interact_res_get, ensure_ascii=False, encoding='gbk').encode('gbk') + "\n"

    def saveToFileSet(self, path):
        """ eyeserver data output to file """

        self.path = path
        lastTime  = os.path.getmtime(self.path)
        try:
            savefile = file(path + '.bak', "w")
        except:
            raise EyeServerStubDataError(path + " not exist")

        savefile.write(self.toStringSet())
        savefile.flush()
        savefile.close()
        os.utime(self.path + ".bak", (lastTime + 1, lastTime + 1))
        os.system("mv " + path + ".bak " + path)
        return True
    
    def saveToFileGet(self, path):
        """ eyeserver data output to file """

        self.path = path
        lastTime  = os.path.getmtime(self.path)
        try:
            savefile = file(path + '.bak', "w")
        except:
            raise EyeServerStubDataError(path + " not exist")

        savefile.write(self.toStringGet())
        savefile.flush()
        savefile.close()
        os.utime(self.path + ".bak", (lastTime + 1, lastTime + 1))
        os.system("mv " + path + ".bak " + path)
        return True

    def touch(self):
        """ create file"""
        ft = os.path.getmtime(self.path) + 1
        t_str = time.strftime('%Y%m%d%H%M.%S', time.localtime(ft))
        cmd_str = "touch -t " + t_str + " " + self.path
        os.system(cmd_str)

class EyeServerStub(ServerComponent):
    """ eyeserver stub"""
    def __init__(self, thread_no, env_path, name, env_num=0, conf_path="", path=""):
        """init"""
        ServerComponent.__init__(self)
        self.name = name
        self.env_path = env_path
        self.env_num = env_num
        self.path = path
        if self.path == "":
            self.path = self.env_path + "/feedas/eyeserver_stub"
        self.conf_eyeserver_stub = FeedAsConf(self, 'eyeserver_stub.conf',
                path=self.path + "/conf/eyeserver_stub.conf", env_num=self.env_num)
        self.conf_eyeserver_connection = FeedAsConf(self, 'eyeserver_connection.conf',
                path=self.env_path + "/feedas/conf/eyeserver_connection.conf", env_num=self.env_num)
        self.eyeserver_stubdata_base = EyeServerStubData()
        self.eyeserver_stubdata = EyeServerStubData()
        self.eyeserver_stubdata_path_set = self.path + "/conf/response_set.dat"
        self.eyeserver_stubdata_path_get = self.path + "/conf/response_get.dat"
        self.eyeserver_stubdata.saveToFileSet(self.eyeserver_stubdata_path_set)
        self.eyeserver_stubdata.saveToFileGet(self.eyeserver_stubdata_path_get)
            
    def setEyeServerData(self, eyeserver_stubdata, type="set"):
        """ set eyeserver data"""
        self.eyeserver_stubdata.loadFromObj(eyeserver_stubdata, type)
        self.eyeserver_stubdata.saveToFileSet(self.eyeserver_stubdata_path_set)
        self.eyeserver_stubdata.saveToFileGet(self.eyeserver_stubdata_path_get)
    
    def setConfValue(self, key, value):
        """ set conf value"""
        if not self.setconf:
            self.conf_eyeserver_stub.backup()
            self.setconf = True
            revertlist.add_file(self.path + "/conf/eyeserver_stub.conf")
        self.conf_eyeserver_stub.setValue(key, value)

    def setListenPort(self, port):
        """ set port"""
        self.ListenPort = port 
        self.conf_eyeserver_stub.setValue("server_port", str(self.ListenPort))
        self.conf_eyeserver_connection.setValue("port", str(self.ListenPort))

    def getListenPort(self):
        """ get conf port"""
        if self.ListenPort == 0:
            self.ListenPort = int(self.conf_eyeserver_stub.getValue("server_port"))
        return self.ListenPort
        
    def getPort(self):
        """get actural port"""
        return self.port

    def recover(self):
        """recover data"""
        self.eyeserver_stubdata.loadFromObj(self.eyeserver_stubdata_base)
        self.eyeserver_stubdata.saveToFileSet(self.eyeserver_stubdata_path_set)
        self.eyeserver_stubdata.saveToFileGet(self.eyeserver_stubdata_path_get)

if __name__ == "__main__":
    eyeserver_data = EyeServerStubData()
    update_list = []
    eyeserver_data.setAd(0, update_list)
    eyeserver_data.saveToFile('./conf/response.dat')
