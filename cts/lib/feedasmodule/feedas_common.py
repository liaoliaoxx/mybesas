# -*- coding:gbk -*-
import os
import sys
import re
import time
import random
from lib.commonlib.component.basecomponent import *
from lib.commonlib.componentlib.basecomponentlib import *
from lib.commonlib.util import getFreePort,waitPortFree
import lib.commonlib.mytime as mytime
import subprocess

RESTR="\w\.\,\x80-\xff"
class FeedAsModuleError(Exception):
    """异常"""                          
    # raise FeedAsModuleError, "message" 
    pass

class FeedAsConf(UlConf):
    notesFlag = "#"
    divideFlag = ":"
    conf_timestamp = {}

    def backup(self):
        os.system("cp "+self.path+" "+self.path+".ctsbak ")
    
    def recover(self):
        env_num = self.__dict__['env_num']
        FeedAsConf.conf_timestamp[str(env_num)] += 1
        if os.path.exists(self.path+".ctsbak"):
           os.utime(self.path+".ctsbak", (self.conf_timestamp[str(env_num)], self.conf_timestamp[str(env_num)]))
           FeedAsConf.conf_timestamp[str(env_num)] += 1
           os.system("mv "+self.path+".ctsbak "+self.path)

    def cfmod(self, key, value, action):
        if os.path.exists(self.path):
            with open(os.devnull, 'w') as devnull:
                cmdline = ["cfmod", "-c", self.path, '-' + action, key + ((':' + str(value)) if action != 'd' else '') ]
                retcode = subprocess.call(cmdline, stdout=devnull)
                if retcode:
                    raise FeedAsModuleError, ' '.join(cmdline)
            env_num = self.__dict__['env_num']
            os.utime(self.path, (self.conf_timestamp[str(env_num)],self.conf_timestamp[str(env_num)]))

    def addKeyValue(self, key, value):
        if os.path.exists(self.path):
            f=open(self.path)
            nf=open(self.path+".bak",'w') 
            while True:
                line=f.readline()
                if len(line)==0:
                    break
                nf.write(line)
            f.close()
            nf.write(key+" "+self.divideFlag+" "+value+"\n")
            nf.flush()
            nf.close()
            env_num = self.__dict__['env_num']
            os.utime(self.path+".bak",(self.conf_timestamp[str(env_num)],self.conf_timestamp[str(env_num)]))
            os.system("mv "+self.path+".bak "+self.path)

    def InsertLine(self, line, line_num):
        if os.path.exists(self.path):
            f=open(self.path)
            nf=open(self.path+'.bak', 'w')
            current_line_num = 1
            while True:
                one_line=f.readline()
                if len(one_line)==0:
                    break
                if int(line_num) == current_line_num:
                    nf.write(line+"\n")
                nf.write(one_line)
                current_line_num+=1
            if current_line_num < line_num:
                return "error:line_num overflow."
            f.close()
            nf.flush()
            nf.close()
            env_num = self.__dict__['env_num']
            os.utime(self.path+".bak",(self.conf_timestamp[str(env_num)],self.conf_timestamp[str(env_num)]))
            os.system("mv "+self.path+".bak "+self.path)
    
    def ModifyLine(self, line, line_num):
        if os.path.exists(self.path):
            f=open(self.path)
            nf=open(self.path+'.bak', 'w')
            current_line_num = 1
            while True:
                one_line=f.readline()
                if len(one_line)==0:
                    break
                if int(line_num) == current_line_num:
                    nf.write(line+"\n")
                    current_line_num+=1
                    continue
                nf.write(one_line)
                current_line_num+=1
            if current_line_num < line_num:
                return "error:line_num overflow."
            f.close()
            nf.flush()
            nf.close()
            env_num = self.__dict__['env_num']
            os.utime(self.path+".bak",(self.conf_timestamp[str(env_num)],self.conf_timestamp[str(env_num)]))
            os.system("mv "+self.path+".bak "+self.path)

    def ModifyByCfmod(self, key, value):
        if os.path.exists(self.path):
            pathlist = self.path.split('run_env')
            if len(pathlist) != 2:
                return  "error:the path don't have run env."
            cmd = ("%slib/translate_scripts/cfmod.as -c %s -u %s:%s >/dev/null" ) % (pathlist[0], self.path, key, value)
            os.system(cmd)
            env_num = self.__dict__['env_num']
            os.utime(self.path, (self.conf_timestamp[str(env_num)],self.conf_timestamp[str(env_num)]))
    
    def InsertByCfmod(self, key, value):
        if os.path.exists(self.path):
            pathlist = self.path.split('run_env')
            if len(pathlist) != 2:
                return  "error:the path don't have run env."
            if value == "":
                cmd = ("%slib/translate_scripts/cfmod.as -c %s -i %s >/dev/null" ) % (pathlist[0], self.path, key)
            else:
                cmd = ("%slib/translate_scripts/cfmod.as -c %s -i %s:%s >/dev/null" ) % (pathlist[0], self.path, key, value)
            os.system(cmd)
            env_num = self.__dict__['env_num']

    def DeleteByCfmod(self, key):
        if os.path.exists(self.path):
            pathlist = self.path.split('run_env')
            if len(pathlist) != 2:
                return  "error:the path don't have run env."
            cmd = ("%slib/translate_scripts/cfmod.as -c %s -d %s >/dev/null" ) % (pathlist[0], self.path, key)
            os.system(cmd)
            env_num = self.__dict__['env_num']

    def setKeyValue(self, key, newkey, value=None):
        ret=None
        pos=0
        lastPos=0
        value = str(value)
        if os.path.exists(self.path):
            f=open(self.path)
            while True:
                line=f.readline()
                if len(line)==0:
                    #raise FeedAsModuleError,key+"is not in conf file:"+self.path
                    break

                lastPos=pos
                pos=f.tell()

                if line[0]==self.notesFlag:
                    continue

                line=line.replace(' ','')
                line=line.replace('\t','')
                keyvalue=line.split(self.divideFlag)
                if key==keyvalue[0]:
                    if value=="None":
                        value = keyvalue[1]
                    keyvalue=newkey+self.divideFlag+value

                    if pos>lastPos:
                        nf=open(self.path+".bak",'w')
                        f.seek(0)
                        text=f.read(lastPos)
                        #text=f.read(lastPos-2)
                        #print text
                        nf.write(text)
                        nf.write(keyvalue+'\n')
                        f.seek(pos)
                        text=f.read()
                        #print text
                        nf.write(text)
                        nf.flush()
                        nf.close()
                        ret=value
                        env_num = self.__dict__['env_num']
                        os.utime(self.path+".bak",(self.conf_timestamp[str(env_num)],self.conf_timestamp[str(env_num)]))
                        os.system("mv "+self.path+".bak "+self.path)
                        break
            f.close()
        else:
            return "not conf file"

    def setValue(self,key,value,flag=1):
        # flag: 控制修改方式
        #       flag=1 只修改第一次出现的key对应的value
        #       flag=0 修改所有出现的key对应的value
        value = str(value)
        if os.path.exists(self.path):
            f=open(self.path)
            nf=open(self.path+".bak",'w') #临时文件
            occur_count=0 #key出现的次数

            for line in f.readlines():
                if line[0]==self.notesFlag:
                    # 原文件的注释行也要保留
                    nf.write(line)
                    continue
                original_line=line
                line=line.replace(' ','')
                line=line.replace('\t','')
                keyvalue=line.split(self.divideFlag)
                if not key==keyvalue[0]:
                    # 若不是要修改的key，则直接拷贝一份
                    nf.write(original_line)
                else:
                    # 若是要修改的key，则进行处理
                    tmp_line=original_line
                    if (1==flag and 0==occur_count) or 0==flag:
                        tmp_line=key+self.divideFlag+value+"\n"
                    nf.write(tmp_line)
                    occur_count+=1
            # nf句柄保存的就是修改好的文件
            nf.flush()
            nf.close()
            f.close()
            env_num = self.__dict__['env_num']
            os.utime(self.path+".bak",(self.conf_timestamp[str(env_num)],self.conf_timestamp[str(env_num)]))
            os.system("mv "+self.path+".bak "+self.path)
        else:
            return False

    def touch(self):
        env_num = self.__dict__['env_num']
        FeedAsConf.conf_timestamp[str(env_num)] += 1
        os.utime(self.path, (self.conf_timestamp[str(env_num)], self.conf_timestamp[str(env_num)]))

class CommonDictFile(object):
    divideFlag = '\t'
    notesFlag  = '#'
    col_name_list = []
    col_count  = 0
    row_count  = 0
    data_dict_list  = []
    data_dict_base = {}
    file_path = ""
    file_error_string = ""
    file_init_string = ""		
    def __init__(self, col_name_list):
        self.col_name_list = col_name_list
        self.col_count = len(self.col_name_list)
        self.row_count = 0
        self.data_dict_list  = []
        self.data_dict_base = {}
        self.file_path = ""
        self.file_error_string = ""
        self.loadFromFileInitString(self.file_init_string)
        self.path = ""

    def getColNameList(self):
        return self.col_name_list

    def getColCount(self):
        return self.col_count

    def getRowCount(self):
        return self.row_count

    def loadFromFileInitString(self, file_init_str):
        lines  = file_init_str.split("\n");
        for line in lines:
            if re.search("^\s*$", line, re.I):
                continue
            if re.search("^\s*\#", line, re.I):
                continue

            values = line.split(self.divideFlag)
            if len(values) != self.col_count:
                raise FeedAsModuleError, "加载文件格式不匹配"

            self.data_dict_list.append({})
            for i in range(len(values)):
                self.data_dict_list[self.row_count][self.col_name_list[i]] = values[i].strip()
            self.row_count += 1
        return True

    def loadFromFile(self, path):
        if os.path.isfile(path):
            datafile = file(path)
            for line_str in datafile:
                if re.search("^\s*$", line_str, re.I):
                    continue
                if re.search("^\s*\#", line_str, re.I):
                    continue

                values = line_str.split(self.divideFlag)
                if len(values) != self.col_count:
                    raise FeedAsModuleError, "加载文件格式不匹配"

                self.data_dict_list.append({})
                for i in range(len(values)):
                    self.data_dict_list[self.row_count][self.col_name_list[i]] = values[i].strip()
                self.row_count += 1
            return True
        else:
            return False

    def loadFromObj(self, obj):
        self.divideFlag = obj.divideFlag
        self.notesFlag  = obj.notesFlag
        self.col_name_list   = obj.col_name_list
        self.col_count  = obj.col_count
        self.row_count  = obj.row_count
        self.data_dict_list  = obj.data_dict_list
        self.data_dict_base  = obj.data_dict_base
        self.file_error_string = obj.file_error_string
        self.file_path = obj.file_path

    def saveToFile(self, path):
        """
        [OUTER API]  文件保存
        @param data: 文件保存的绝对路径
        @type data: string
        @return: 是否保存成功
        @rtype: bool
        """
        self.path = path
        lastTime  = os.path.getmtime(self.path)
        savefile = file(self.path + ".bak","w")
        if not savefile:
            return False
        else:
            savefile.write(self.toString())
        savefile.flush()
        savefile.close()
        os.utime(self.path+".bak", (lastTime+1, lastTime+1))

        if not os.path.isfile(path + ".databak"):
            os.system("cp " + path + " " + path + ".databak")

        os.system("mv "+path+".bak "+path)
        return True

    def toString(self):
        """
        [OUTER API]将文件内容转换成字符串输出
        @return: 文件内容字符串
        @rtype: string
        """
        str_content = ""
        for row in self.data_dict_list:
            for i in range(self.col_count):
                str_content += str(row[self.col_name_list[i]])
                if i!=self.col_count-1:
                    str_content += self.divideFlag
            str_content += "\n"
        if not self.file_error_string == "":
            str_content += self.file_error_string.rstrip()
            str_content += "\n"
        return str_content

    def get(self, line):
        """
        [OUTER API]获取指定行的数据
        @param line: 指定行号
        @type line: int
        @return: 指定行的数据，以dict的方式返回,如果没有数据，抛异常
        @rtype: dict
        """
        return self.data_dict_list[line-1]

    def set(self, line, **data):
        """
        [OUTER API]对指定行的数据设定
        @param line: 指定行号
        @type line: int
        @param data: 设置的数据，dict类型
        @type data: dict
        @return: 设置数据是否成功
        @rtype: bool
        """
        for key in data.keys():
            if key not in self.col_name_list:
                raise FeedAsModuleError, key+"不在字典中"
        self.data_dict_list[line-1].update(**data)
        return True

    def delete(self, line):
        """
        [OUTER API] 删除指定行号的数据
        @param line: 指定行号
        @type line: int
        @return: 删除是否成功
        @rtype: bool
        """
        del self.data_dict_list[line-1]
        return True

    def append(self, **data):
        """
        [OUTER API] 在文件末尾添加一行数据
        @param data: 添加的数据
        @type data: dict
        @return: 是否添加成功
        @rtype: bool
        """
        for key in data.keys():
            if key not in self.col_name_list:
                raise FeedAsModuleError, key+"不在字典中"

        self.data_dict_list.append({})
        self.data_dict_list[self.row_count].update(self.data_dict_base)
        self.data_dict_list[self.row_count].update(**data)
        self.row_count += 1
        return True

    def appendErrorStr(self, string):
        """
        [OUTER API] 在文件中增加一行无格式校验数据
        @param data: 添加的数据
        @type data: string
        @return: 是否添加成功
        @rtype: bool
        """
        self.file_error_string += string.rstrip()
        self.file_error_string += "\n"

    def recover(self):
        """
        [OUTER API]  文件恢复
        @param data: 文件保存的绝对路径
        @type data: string
        @return: 是否恢复成功
        @rtype: bool
        """
        self.row_count  = 0
        self.data_dict_list  = []
        self.file_error_string = ""
        self.loadFromFileInitString(self.file_init_string)
        self.saveToFile(self.path)
        return True

class CommonLogFile(Component):
    """
    通用Log处理函数
    """
    path = ""
    """
    文件路径
    """
    contents = []
    """
    文件的内容，以数组形式存储，每个元素代表一行
    """

    def __init__(self, parent, a, path=""):
        if not parent:
            return None
        self.a = a
        self.path = path

    def getLine(self, line):
        """
        [OUTER API]返回文件中指定的行号数据
        @param line: 行号，从0开始
        @type line: int
        @return: 返回指定行的字符串
        @rtype: string
        """
        if os.path.isfile(self.path):
            logfile = file(self.path)
            self.contents = logfile.readlines()
            logfile.close()
        else:
            print "path[%s] not isfile"%(self.path)
            return None
        return self.contents[line]

    def getLength(self):
        """
        [OUTER API]返回文件的行数
        @return: 文件的行数
        @rtype: int
        """
        if os.path.isfile(self.path):
            logfile = file(self.path)
            self.contents = logfile.readlines()
            resfile.close()
        else:
            print "path[%s] not isfile"%(self.path)
            return None
        return len(self.contents)

    def toString(self):
        """
        [OUTER API]以字符串的形式返回整个文件的内容
        @return: 包含整个文件的字符串
        @rtype: string
        """
        if os.path.isfile(self.path):
            logfile = file(self.path)
            self.contents = logfile.readlines()
            logfile.close()
        else:
            print "path[%s] not isfile"%(self.path)
            return None

        ret_str = ""
        for str in self.contents:
            ret_str += str
        return ret_str

    def toFormatStr(self):
        """
        [OUTER API]以字符串的形式返回整个文件的内容
        @return: 包含整个文件的字符串
        @rtype: string
        """
        if os.path.isfile(self.path):
            logfile = file(self.path)
            self.contents = logfile.readlines()
            logfile.close()
        else:
            print "path[%s] not isfile"%(self.path)
            return None

        ret_str = ""
        for str in self.contents:
            ret_str += str
        return ret_str

def getPid(prog_name, prog_path, user):
    prog = prog_path+"/"+prog_name
    prog = prog.replace('//', '/')
    pids=os.system('pgrep -u '+user+' '+prog_name +'>'+prog_path+'/.templine')
    temp = file(prog_path+"/.templine")
    for pid in temp:
        pid = pid.rstrip()
        os.system('ls -l /proc/'+pid+'/exe 2>/dev/null >'+prog_path+'/.ls.templine')
        templs = file(prog_path+"/.ls.templine")
        for info in templs: 
            info = info.rstrip()
            infos = info.split()
            path = infos[len(infos)-1]
            if path==prog: 
                temp.close()
                templs.close()
                return pid
        templs.close()  
    temp.close()
    return "-1"         

def getProgramInfo(pid):
    ret_info = {}
    if int(pid)<0:
        return None
    status_file = file("/proc/"+pid+"/status")
    if not status_file:
        return None
    lines = status_file.readlines()
    status_file.close() 
    for info in lines:
        infos = info.split(":")
        if len(infos)!=2:
            return None
        infos[0] = infos[0].strip()
        infos[1] = infos[1].strip()
        if infos[0]=='Pid':
            if pid != infos[1]:
                status_file.close()
                return None
        if infos[0] == "Threads":
            ret_info['Threads'] = infos[1] 
    return ret_info
    
def checkProgramRun(prog_name, prog_path, user):
    pid = getPid(prog_name, prog_path, user)
    if int(pid)>=0:
        return True
    return False

def checkUntilRun(prog_name, prog_path, user, threads_num, timeout=200):
    while timeout>0:
        timeout -= 1
        prog_info = getProgramInfo(getPid(prog_name, prog_path, user))
        if not prog_info:
            mytime.sleep(0.1)
            continue
        if int(prog_info['Threads']) >= threads_num:
            return True
        mytime.sleep(0.1)
    return False
    
"""
import socket
import thread
def getFreePort(timeout=1000):
    random.seed(time.time()+thread.get_ident()+os.getpid())
    while timeout>0:
        timeout -= 1
        free_port = random.randint(1024,61024)
        sk = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        try:    
            sk.bind(("127.0.0.1",free_port))
        except Exception,e:
            print >>sys.stderr, free_port,"is used",e,
            mytime.sleep(random.randint(1,10)/100)
            continue
        sk.setsockopt(socket.SOL_SOCKET,socket.SO_REUSEADDR,1)
        sk.close()
    return free_port
"""

class Level2Dict(object):
    divideFlag = '\t'
    notesFlag  = '#'
    row_count  = 0
    file_path = ""
    file_error_string = ""
    def __init__(self):
        self.file_path = ""
        self.file_error_string = ""
        self.data_array = []

    def loadFromObj(self, obj):
        self.divideFlag = obj.divideFlag
        self.notesFlag  = obj.notesFlag
        self.row_count  = obj.row_count
        self.file_error_string = obj.file_error_string
        self.file_path = obj.file_path
        self.data_array = obj.data_array

    def saveToFile(self, path):
        """
        [OUTER API]  文件保存
        @param data: 文件保存的绝对路径
        @type data: string
        @return: 是否保存成功
        @rtype: bool
        """
        self.path = path
        lastTime  = os.path.getmtime(self.path)

        savefile = file(self.path + ".bak","w")
        if not savefile:
            return False
        else:
            savefile.write(self.toString())
        savefile.flush()
        savefile.close()
        os.utime(self.path+".bak", (lastTime+1, lastTime+1))
        os.system("mv "+path+".bak "+path)
        return True

    def toString(self):
        """
        [OUTER API]将文件内容转换成字符串输出
        @return: 文件内容字符串
        @rtype: string
        """
        str_content = ""
        for row in self.data_array:
            i = 0
            for i in range(len(row)):
                str_content += str(row[i])
                if i != len(row)-1:
                    str_content += self.divideFlag
            str_content += "\n"
        if not self.file_error_string == "":
            str_content += self.file_error_string.rstrip()
            str_content += "\n"
        return str_content

    def set(self, line, row=[]):
        """
        [OUTER API]对指定行的数据设定
        @param line: 指定行号
        @type line: int
        @param data: 设置的数据，dict类型
        @type data: dict
        @return: 设置数据是否成功
        @rtype: bool
        """
        self.data_array[line-1] = row
        return True

    def append(self, row=[]):
        """
        [OUTER API] 在文件末尾添加一行数据
        @param data: 添加的数据
        @type data: dict
        @return: 是否添加成功
        @rtype: bool
        """
        self.data_array.append([])
        self.data_array[self.row_count]= row
        self.row_count += 1
        return True

    def appendErrorStr(self, string):
        """
        [OUTER API] 在文件中增加一行无格式校验数据
        @param data: 添加的数据
        @type data: string
        @return: 是否添加成功
        @rtype: bool
        """
        self.file_error_string += string.rstrip()
        self.file_error_string += "\n"

    def recover(self):
        """
        [OUTER API]  文件恢复
        @param data: 文件保存的绝对路径
        @type data: string
        @return: 是否恢复成功
        @rtype: bool
        """
        self.row_count  = 0
        self.data_array  = []
        self.file_error_string = ""
        self.saveToFile(self.path)
        return True

"""



if __name__=="__main__":
    print checkProgramRun("python", "/home/work/safe_psqa/tool/python/bin")
    print checkProgramRun("python", "/home/work/safe_psqa/tool/")
    print checkProgramRun("pytho", "/home/work/safe_psqa/tool/python/bin")

if __name__ == "__main__":
    a = Level2Dict()
    a.append([10,20,0.5,8])
    a.append([20,0.5,8])
    a.append([30,20,0.5,8,4])
    a.saveToFile("test.txt")
"""
