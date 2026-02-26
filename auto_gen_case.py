# -*- coding:gbk -*-

"""
@ cts case用例智能书写
"""

import os
import sys
import getopt
import traceback
import logging
import inspect
import socket
import getpass
from tempfile import mkstemp
from shutil import move
from os import fdopen, remove

import time
# import MySQLdb

# ========= 初始化logging ==========
SUCCESS = 25    # 高于INFO, 小于WARNING
DIAGNOSE = 35   # 高于WARNING, 小于ERROR
def init_logging():
    """
    @summary :
    """
    # 增加一个SUCCESS层级
    logging.addLevelName(SUCCESS, "SUCCESS")

    # 增加一个DIAGNOSE层级
    logging.addLevelName(DIAGNOSE, "DIAGNOSE")

# 调用全局初始化函数
init_logging()
# ========= （end）初始化logging ==========


# ========= 全局函数 =========
def update_nest_level(kwargs):
    """
    @summary: 更新kwargs中的nest_level，如果存在就+1，如果不存在就置为1
    """
    if "nest_level" in kwargs:
        kwargs["nest_level"] += 1
    else:
        kwargs["nest_level"] = 1
# ========= (end)全局函数 =========


class _xtslog(object):
    def __init__(self, logger_name="xtslog", tag_name=""):
        self.logger_name = logger_name
        self.logger = logging.getLogger(logger_name)
        self.tag_name = tag_name

        # 其他成员
        self.sh = None
        self.fmt_sh = None
        self.logpath = None

        # 设置总的logger level
        self.logger.setLevel(logging.DEBUG)

    def set_tag_name(self, tag_name):
        """
        @ summary :
        """
        self.tag_name = tag_name

    # -------- 屏幕日志设置 --------
    def init_stream_handler(self):
        """
        @ summary : 判断是否重复init
        """
        for h in self.logger.handlers:
            if isinstance(h, logging.StreamHandler):
                self.warning("Logger %s already has stream handler, ignore this one", self.logger_name)
                return


        # 屏幕输出info级别以上的日志
        sh = logging.StreamHandler(sys.stderr)
        sh.setLevel(logging.INFO)

        # 屏幕输出日志格式
        self.fmt_sh = logging.Formatter(
            "[\033[1;%(colorcode)sm%(levelname)-1s\033[0m %(asctime)s]%(message)s", 
            "%m-%d %H:%M:%S")
        sh.setFormatter(self.fmt_sh)

        # 将handler加入logger
        self.logger.addHandler(sh)

        # 保存屏幕输出的句柄，后续可以更改
        self.sh = sh

    def set_no_color(self):
        """
        @ summary : 不在屏幕上输出有颜色的日志
        """
        self.fmt_sh = logging.Formatter(
            "[%(levelname)-1s %(asctime)s] %(message)s",
            "%m-%d %H:%M:%S")
        self.sh.setFormatter(self.fmt_sh)

    def set_sh_debug(self):
        """
        @ summary: 屏幕输出debug日志
        """
        self.sh.setLevel(logging.DEBUG)
    # -------- （end）屏幕日志设置 --------

    def set_sh_warning(self):
        """
        @summary: 屏幕输出warningfatal日志
        """
        self.sh.setLevel(logging.WARNING)

    def set_sh_info(self):
        """
        @summary: 屏幕输出info日志
        """
        self.sh.setLevel(logging.INFO)

    # -------- （end）屏幕日志设置 --------
    # -------- 文件日志设置 --------
    def init_logger(self, logpath, mode="w", force=False):
        """
        @summary: 初始化文件日志处理器
        @param mode: 'w' for overwrite, 'a' for append
        @param force: 为False时以第一次为准，忽略后续init；为True时以最后一次为准，覆盖之前的init
        """
        # 判断是否重复init
        fhs = [fh for fh in self.logger.handlers if isinstance(fh, logging.FileHandler)]
        if fhs:
            # 已经有file handler了
            if force:
                # 强制更新
                map(self.logger.removeHandler, fhs)
            else:
                # 以第一次为准
                self.warning("Logger %s already has file handler\nIgnore this one:\
                     %s\nReserve old one: %s", self.logger_name, logpath, self.logpath)
                return


        # 创建日志目录
        logdir = os.path.dirname(logpath)
        if logdir:
            cmd = "mkdir -p " + logdir
            os.system(cmd)

        # 日志文件输出所有级别的日志
        fh = logging.FileHandler(logpath, mode)
        fh.setLevel(logging.DEBUG)

        # 文件输出日志格式
        fmt_fh = logging.Formatter(
            "[%(levelname)-1s %(asctime)s] [%(tagname)s][%(myfn)s:%(mylno)d:%(myfunc)s] %(message)s",
            "%m-%d %H:%M:%S")
        fh.setFormatter(fmt_fh)

        # 将handler加入logger
        self.logger.addHandler(fh)

        # wf日志文件输出warning级别以上的日志
        fh_wf = logging.FileHandler(logpath + ".wf", mode)
        fh_wf.setLevel(logging.WARNING)

        # 文件输出日志格式
        fmt_fh_wf = logging.Formatter(
            "[%(levelname)-1s %(asctime)s] [%(tagname)s][%(myfn)s:%(mylno)d:%(myfunc)s] %(message)s",
            "%m-%d %H:%M:%S")
        fh_wf.setFormatter(fmt_fh_wf)

        # 将handler加入logger
        self.logger.addHandler(fh_wf)

        # 保存logpath，便于unpickle
        self.logpath = logpath
    # -------- (end)文件日志设置 --------

    # -------- 日志打印函数 --------
    def debug(self, msg, *args, **kwargs):
        """
        @ summary : 
        """
        self.__update_caller(kwargs)
        msg = self._handle_msg(msg, args, kwargs)
        self._update_kwargs(kwargs, "0")    # 白色
        self.logger.debug(msg, **kwargs)

    def info(self, msg, *args, **kwargs):
        """
        @ summary :
        """
        self.__update_caller(kwargs)
        msg = self._handle_msg(msg, args, kwargs)
        self._update_kwargs(kwargs, "36")   # 浅蓝色
        self.logger.info(msg, **kwargs)

    def success(self, msg, *args, **kwargs):
        """
        @ summary :
        """
        self.__update_caller(kwargs)
        msg = self._handle_msg(msg, args, kwargs)
        self._update_kwargs(kwargs, "32")   # 绿色
        self.logger.log(SUCCESS, msg, **kwargs)

    def warning(self, msg, *args, **kwargs):
        """
        @ summary:
        """
        self.__update_caller(kwargs)
        msg = self._handle_msg(msg, args, kwargs)
        self._update_kwargs(kwargs, "33")   # 黄色
        self.logger.warning(msg, **kwargs)

    def diagnose(self, msg, *args, **kwargs):
        """
        @ summary :
        """
        pass
        self.__update_caller(kwargs)
        msg = self._handle_msg(msg, args, kwargs)
        self._update_kwargs(kwargs, "35")   # 粉红色
        self.logger.log(DIAGNOSE, msg, **kwargs)

    def error(self, msg, *args, **kwargs):
        """
        @ summary :
        """
        self.__update_caller(kwargs)
        msg = self._handle_msg(msg, args, kwargs)
        self._update_kwargs(kwargs, "31")   # 红色
        self.logger.error(msg, **kwargs)

    def critical(self, msg, *args, **kwargs):
        """
        @ summary :
        """
        self.__update_caller(kwargs)
        msg = self._handle_msg(msg, args, kwargs)
        self._update_kwargs(kwargs, "41")   # 红底
        self.logger.critical(msg, **kwargs)
    # -------- （end）日志函数 --------

    # -------- find caller --------
    def __update_caller(self, kwargs):
        """
        @summary: 更新kwargs中的caller信息
        @attention:
         - 必须直接被debug等函数调用
         - 不能被子类改写
        """
        # 设置nest_level
        if "nest_level" in kwargs:
            nest = kwargs["nest_level"]
            del kwargs["nest_level"]
        else:
            nest = 0    # 默认为0

        # 获取正确的栈信息
        try:
            frame = inspect.stack()[2 + nest]     # 默认向上数2层：__update_caller <- log functions <- log invoker
            _, fn, lno, func, _, _ = frame
            fn = os.path.basename(fn)
        except Exception:
            fn, lno, func = "(unknown file)", 0, "(unknown function)"

        # 设置extra字典
        if not "extra" in kwargs:
            # kwargs中没有extra字典，创建它
            kwargs["extra"] = {}
            kwargs["extra"]["myfn"] = fn
            kwargs["extra"]["mylno"] = lno
            kwargs["extra"]["myfunc"] = func
    # -------- (end)find caller --------

    # -------- msg修正函数 --------
    def _handle_msg(self, msg, args, kwargs):
        """
        @ summary :
        """
        if args:
            msg = msg % args
        msg = self.__encgb_excinfo(msg, kwargs)

        msg = self.__indent_msg(msg.rstrip(), args)
        return msg

    def __encgb_excinfo(self, msg, kwargs):
        """
        @summary: 将kwargs中的exc_info，转码为gb18030后merge到msg中
        @attention: exc_info为traceback三元组时，不进行转码
        """
        if not "exc_info" in kwargs or not kwargs["exc_info"] or isinstance(kwargs["exc_info"], tuple):
            # kwargs不存在exc_info
            # 或者 exc_info为False
            # 或者 exc_info为tuple
            return msg

        # exc_info为True
        del kwargs["exc_info"]

        s = traceback.format_exc()
        return msg

    def __indent_msg(self, msg, args):
        """
        @summary: 将msg从第2行开始indent
        """
        msg_lines = msg.splitlines(True)
        if not msg_lines:
            msg_lines = [""]

        msg_indent_lines = []
        msg_indent_lines.append(msg_lines[0])
        msg_indent_lines.extend(["  - " + line for line in msg_lines[1:]] )

        return "".join(msg_indent_lines)
    # -------- (end)msg修正函数 --------

    # -------- kwargs修正函数 --------
    def _update_kwargs(self, kwargs, colorcode):
        """
        @ summary
        """
        # 设置extra字典
        kwargs["extra"]["colorcode"] = colorcode

        # 设置extra字典中的tagname
        if "tag_name" in kwargs:
            tagname = kwargs["tag_name"]
            del kwargs["tag_name"]
        else:
            tagname = self.tag_name
        kwargs["extra"]["tagname"] = tagname

        # 清除非法键值
        self.__clean_kwargs(kwargs)

    def __clean_kwargs(self, kwargs):
        """
        @summary: 清除kwargs中的非法键值
        """
        for key in kwargs.keys():
            if key not in ("exc_info", "extra"):
                del kwargs[key]
    # -------- (end)kwargs修正函数 --------


class LogProxy(object):
    """
    @summary: logger代理类，全局唯一
    """
    def __init__(self, inst):
        """
        @ summary
        """
        self.set_instance(inst)

    def set_instance(self, inst):
        """
        @ summary
        """
        self.inst = inst

    def __getattr__(self, name):
        """
        @summary: 将不存在的成员访问，委托给self.inst
        """
        return getattr(self.inst, name)


# xtslog 全局句柄，默认设置屏幕输出
xtslog = LogProxy(_xtslog())
xtslog.init_stream_handler()

class AutoGenCase(object):
    """
    @ 自动书写case类
    """

    def __init__(self):
        """
        @ summary
        """
        cur_path=os.getcwd()
        self.template_python_name = ""
        self.template_test_name = ""

    def call_case_select(self, module_name, dync_name, conf_file):
        """
        调用case选择服务
        输入:无特定输入,但需要运行在有代码diff的模块路径下
        输出:auto_gen_case.txt, 包含本次代码升级所影响的所有case
        # TODO-litong08-需要优化,SA服务太耗时
        """
        dync_list = ",".join(dync_name)
        cmd = "sh intelligent_write.sh \"" + module_name + "\" \"" + dync_list + "\" \"" + conf_file + "\""
        os.system(cmd)
        return 0

    def select_one_case(self, filepath):
        """
        在auto_gen_case.txt中根据一定策略选出唯一一个case:test
        NOTICE-目前采取永远选择第一行case:test的策略
        """
        if not os.path.exists(filepath):
            xtslog.warning("CASE选择未选出任何case,无法自动书写case.")
            return
        with open(filepath, "r") as f:
            for line in f:
                line = line.strip()
                if line.find(":") < 0:
                    continue
                self.template_python_name = line.split(":")[0]
                self.template_test_name = line.split(":")[1]
                return 0

    def gen_case(self, case_name, dync_name_group, conf_file, is_new_case_mode=False):
        """
        根据给定的case,构造新case
        输入:
            1.case名
            2.动态开关,多个以逗号分隔
            3.是否新增case模式, 默认追加
        输出:一个不包含任何assert语句的新case
        """

        filepath = "cts/" + self.template_python_name
        if not os.path.exists(filepath):
            xtslog.warning("模板文件为空, case书写中断并返回.")
            return

        # 思路如下:

        # 读取模板文件到lines列表中
        lines = []
        dync_name_str = ""
        fp_read = open(filepath, "r")
        for line in fp_read:
            lines.append(line)
        
        # 读取模板test到lines1中
        start_line_number = 0
        end_line_number = 0

        # 找到读取的起始行
        for line, value in enumerate(lines):
            if value.find(self.template_test_name + "(self)") >= 0:
                start_line_number = line + 1

        # 找到读取的结束行
        print len(lines)
        for line, value in enumerate(lines):
            if line <= start_line_number:
                continue
            if value.find("def test") >= 0:
                end_line_number = line
                break
            elif line == len(lines) - 1:
                end_line_number = line + 1
                break
        
        xtslog.info("template start line is " + str(start_line_number))
        xtslog.info("template end line is " + str(end_line_number))

        lines1 = []
        for line, value in enumerate(lines):
            if line > start_line_number and line < end_line_number:
                lines1.append(value)

        # 插入描述信息
        lines1.insert(0, "        \"\"\"Owner:" + getpass.getuser() + "\"\"\"" + "\n")
        lines1.insert(1, "        \"\"\"Desc:auto-write-case\"\"\"" + "\n")
        lines1.insert(2, "        \"\"\"Story:\"\"\"" + "\n")
        if is_new_case_mode == True:
            lines1.insert(0, "    def " + case_name + "(self):" + "\n")
        else:
            lines1.insert(0, "\n    ###\n")
            lines1.insert(0, "\n    ###\n")

        # 需要将动态开关插入到lines合适的位置
        for line, value in enumerate(lines1):
            # print(value)
            if value.find("DYNC_") >= 0:
                if value.find("ModifyConfByCfmod") >= 0:
                    for dync_name in dync_name_group:    
                        lines1.insert(line, value)
                        dync_name_str = "self.t.feedas.ModifyConfByCfmod(\"switches\", \"DYNC_" \
                         + dync_name + "\", \"1\")"
                        lines1[line] = lines1[line].replace(value.strip(), dync_name_str)
                    break
                elif value.find("{") >= 0:
                    # 找到"{"位置,并在其后插入dync_name_group
                    # print("before:" + value)
                    for dync_name in dync_name_group:
                        dync_name_str = dync_name_str + "\"DYNC_" + dync_name + "\":\"1\","
                    # print(dync_name_str)
                    value = value.replace("{", "{" + dync_name_str)
                    lines1[line] = value
                    break
                else:
                    for dync_name in dync_name_group:
                        dync_name_str = dync_name_str + "\"DYNC_" + dync_name + "\":\"1\","
                    lines1.insert(line, value)
                    lines1[line] = lines1[line].replace(value.strip(), dync_name_str)
                    break

        # 将所有的exp_str和AssertTrue行置空
        for line, value in enumerate(lines1):
            if value.find("exp_str") >= 0:
                lines1[line] = "        exp_str=\"\"" + "\n"
            if value.find("AssertTrue") >= 0 or value.find("AssertFalse") >= 0:
                lines1[line] = "        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))" + "\n"

        # 将新case代码插入
        i = 0
        for index in range(end_line_number, 9999):
            if i < len(lines1):
                lines.insert(index, lines1[i])
                i = i + 1
        
        fp_write = open("temp_case.txt", "w")
        s = "".join(lines)
        fp_write.write(s)
        fp_write.close()

        # 插入switches.ocnf
        for dync_name in dync_name_group:
            flag = 0
            for line in open(conf_file):
                line = line.replace(' ', '')
                dync = "DYNC_" + dync_name + ":"
                if dync in line:
                    flag = 1
                    break
            if flag == 0:
                os.system("echo DYNC_" + dync_name + " : 0 >>" + conf_file)

        # 覆盖原文件
        os.system("mv temp_case.txt " + filepath)

        os.system("rm -rf temp_case.txt")

def help():
    """
    @ 使用帮助
    """
    xtslog.info("\n"
    "case用例智能书写服务,详情参考http://wiki.baidu.com/pages/viewpage.action?pageId=979956989\n"
    "请按照以下方式调用:\n"
    "   python auto_gen_case.py -m module_name -d dync_name -n test_read_cache -a\n"
    "参数详解:\n"
    "   -m|--module_name:模块名(例如:baidu/native-ads/feedas\n"
    "   -d|--dync:本次新增动态开关名.(仅支持传入一个开关，若新增多个开关需要多次分开调用)\n"
    "   -n|--name:本次新增的case名.\n"
    "   -a|--add:表示是否新增case的方式来书写.\n"
    "-----------------------------------------------------------------\n"
    "如有其他使用问题或建议,请联系wangchuanwen@baidu.com"
    )

def mysql_cmd(cmd):
    """
    @ summary 访问mysql数据库
    cmd: 一个完整的mysql增删改查命令
    """
    mysql_hostname = "smartbns.haichuancommon3-bmi0000.xdb.all.serv"
    mysql_username = "xts_dev_w"
    mysql_password = "xts_dev_online"
    mysql_port = "5954"
    mysql_db_name = "xts_online"
    pre_cmd = "mysql " + "-h" + mysql_hostname + " -u" + mysql_username + " -p" + \
         mysql_password + " -P" + mysql_port + " -Dxts_temp_database"
    print(pre_cmd + " -e " + "\"" + cmd + "\"")
    os.system(pre_cmd + " -e " + "\"" + cmd + "\"")

def main(argv):
    """
    @ 主流程函数
    """
    case_name = ""
    dync_name_group = []
    conf_file = ""
    is_new_case_mode = False  # 是否是新增case模式, 默认在已有case上追加
    
    xtslog.init_logger("./test.log")
    xtslog.info("日志存储文件为test.log.wf")

    try:
        opts, args = getopt.getopt(argv[1:], "hm:d:c:n:a", ["module=", "switches=", "conf_file=", "casename="])
    except getopt.GetoptError:
        help()
        sys.exit(2)

    for opt, arg in opts:
        if opt == '-h':
            help()
            sys.exit()
        elif opt in ("-m", "--module"):
            module_name = arg
        elif opt in ("-d", "--dync"):
            dync_name_group = arg.split(",")
        elif opt in ("-c", "--conf_file"):
            conf_file = arg
        elif opt in ("-n", "--casename"):
            case_name = arg
        elif opt in ("-a", "--add"):
            is_new_case_mode=True

    if len(dync_name_group) == 0:
        help()
        sys.exit(-1)
    
    if len(conf_file) == 0:
        conf_file="cts/base_env/conf/switches.conf"
    
    # 输入了-a参数,但是没有输入case名
    if len(case_name) == 0 and is_new_case_mode == True:
        xtslog.error("请输入case名!")
        help()
        sys.exit(-1)


    autogencase = AutoGenCase()

    xtslog.info("传入的开关为:" + ",".join(dync_name_group))
    # NOTICE-调用case选择服务,选出case集合
    xtslog.info("正在调用智能用例推荐服务,请耐心等待.")
    ret = autogencase.call_case_select(module_name, dync_name_group, conf_file)
    if ret != 0:
        xtslog.error("调用智能用例推荐服务失败, 请重试或联系对应QA协助解决该问题.")
        sys.exit(-1)
    else:
        xtslog.info("智能用例推荐执行成功.")

    ret = autogencase.select_one_case("auto_gen_case.txt")
    if ret != 0:
        xtslog.error("未找到任何模板, 请重试或联系对应QA协助解决该问题.")
        sys.exit(-1)
    else:
        xtslog.info("恭喜,模板case为:" + autogencase.template_python_name + 
        ":" + autogencase.template_test_name)
    
    # 生成一个新case
    xtslog.info("正在生成case,请耐心等待.")
    autogencase.gen_case(case_name, dync_name_group, conf_file, is_new_case_mode)

    xtslog.info("当前case名是cts/" + autogencase.template_python_name + ":" + case_name)

    # TODO-litong08-数据入库
    # create_time-case_name-owner-commitid
    create_time = time.strftime("%Y-%m-%d %H:%M:%S", time.localtime())
    xtslog.info("case创建时间为" + create_time)

    #os.system("git log | head -1 | awk '{;print $2}' > commitid")
    #fp_commitid = open("commitid", "r")
    #commitid = fp_commitid.read().rstrip("\n")
    #xtslog.info("当前commitid为" + commitid)
    #os.system("rm -rf commitid")

    owner=getpass.getuser()
    xtslog.info("case owner为" + owner)
    
    # 数据暂存afs
    hdc_path="hdc-im.baidu.com:/home/hdc/ecom_im/litong08/auto_write_case.xls"
    xtslog.info("case信息正在入库,稍等片刻.")
    os.system("rm -rf hdc && wget -q hdc.baidu-int.com:9119/home/nfs/release/hdc && chmod a+x hdc")
    os.system("./hdc -get " + hdc_path + " ./")
    cmd_str = "echo " + "\"" + create_time + "--" + \
        autogencase.template_python_name + ":" + case_name + "--" + \
            owner + "--DYNC name--" + ",".join(dync_name_group) + "\"" + " >> auto_write_case.xls"
    os.system(cmd_str)
    os.system("./hdc -put -p CAPHI2008 ./auto_write_case.xls hdc-im.baidu.com:/home/hdc/ecom_im/litong08")
    xtslog.info("case信息入库成功!")

if __name__ == "__main__":
    main(sys.argv)
    #main(sys.argv[1:])
