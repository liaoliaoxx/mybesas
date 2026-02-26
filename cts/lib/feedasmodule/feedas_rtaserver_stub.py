""" rtaserver module """
import os
import sys
import time
import json
import copy
from lib.feedasmodule.feedas_common import *
from lib.commonlib.ServerComponent import *
from lib.commonlib.filelistutil import revertlist

class FeedRtaServerStubData(object):
    """rtaserver data"""
    interact_name_list = []

    def __init__(self):
        self.interact_name_list = ["rta_url", "token", "res", "user_score",
                "ad_results", "strategy_results", "rta_bid_rise", "qid"]
        self.interact_res_dict = {'interact_res': []}

    def setInteractRes(self, num, dictlist=[]):
        """ set interact res """
        if (num <= 0) or (len(dictlist) != 0 and len(dictlist) != num):
            raise FeedRtaServerStubDataError("num arg error")

        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.interact_name_list:
                    raise FeedRtaServerStubDataError(key + " not in dict")

        self.interact_res_dict['interact_res'] = dictlist
        return True

    def loadFromObj(self, obj):
        """ load from obj"""
        self.interact_name_list = obj.interact_name_list
        self.interact_res_dict = obj.interact_res_dict

    def toString(self):
        """ file content convert str output """
        return json.dumps(self.interact_res_dict, ensure_ascii=False, encoding='gbk').encode('gbk') + "\n"

    def saveToFile(self, path):
        """ rtaserver data output to file """

        self.path = path
        lastTime  = os.path.getmtime(self.path)
        try:
            savefile = file(path + '.bak', "w")
        except:
            raise FeedRtaServerStubDataError(path + " not exist")

        savefile.write(self.toString())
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

class RtaServerStub(ServerComponent):
    """ rtaserver stub"""
    def __init__(self, thread_no, env_path, name, env_num=0, conf_path="", path=""):
        """init"""
        ServerComponent.__init__(self)
        self.name = name
        self.env_path = env_path
        self.env_num = env_num
        self.path = path
        if self.path == "":
            self.path = self.env_path + "/feedas/rtaserver_stub"
        self.conf_rtaserver_stub = FeedAsConf(self, 'rtaserver_stub.conf',
                path=self.path + "/conf/rtaserver_stub.conf", env_num=self.env_num)
        self.conf_rtaserver_connection = FeedAsConf(self, 'rtaserver_connection.conf',
                path=self.env_path + "/feedas/conf/rtaserver_connection.conf", env_num=self.env_num)
        self.rtaserver_stubdata_base = FeedRtaServerStubData()
        self.rtaserver_stubdata = FeedRtaServerStubData()
        self.rtaserver_stubdata_path = self.path + "/conf/response.dat"
        self.rtaserver_stubdata.saveToFile(self.rtaserver_stubdata_path)
            
    def setRtaServerData(self, rtaserver_stubdata):
        """ set rtaserver data"""
        self.rtaserver_stubdata.loadFromObj(rtaserver_stubdata)
        self.rtaserver_stubdata.saveToFile(self.rtaserver_stubdata_path)

    def setConfValue(self, key, value):
        """ set conf value"""
        if not self.setconf:
            self.conf_rtaserver_stub.backup()
            self.setconf = True
            revertlist.add_file(self.path + "/conf/rtaserver_stub.conf")
        self.conf_rtaserver_stub.setValue(key, value)

    def setListenPort(self, port):
        """ set port"""
        self.ListenPort = port 
        self.conf_rtaserver_stub.setValue("server_port", str(self.ListenPort))
        self.conf_rtaserver_connection.setValue("port", str(self.ListenPort))

    def getListenPort(self):
        """ get conf port"""
        if self.ListenPort == 0:
            self.ListenPort = int(self.conf_rtaserver_stub.getValue("server_port"))
        return self.ListenPort
        
    def getPort(self):
        """get actural port"""
        return self.port

    def recover(self):
        """recover data"""
        self.rtaserver_stubdata.loadFromObj(self.rtaserver_stubdata_base)
        self.rtaserver_stubdata.saveToFile(self.rtaserver_stubdata_path)

if __name__ == "__main__":
    rtaserver_data = FeedRtaServerStubData()
    update_list = []
    rtaserver_data.setAd(0, update_list)
    rtaserver_data.saveToFile('./conf/response.dat')
