# -*- coding:utf-8 -*-
##########################################################################
#
# Copyright (c) 2017 Baidu.com, Inc. All Rights Reserved
#
##########################################################################
"""
gen feedcc stub

Authors: zhangqian(zhangqian24@baidu.com)
Date:    2017/10/30 19:58:09
"""
import getopt
import os
import re
import sys

class FeedasFilter(object):
    """feedas adv filter"""
    def __init__(self, log_path, notice_path):
        self.log_path = log_path
        self.notice_path = notice_path
        
        self.__get_feedas_code()
    
    def __get_feedas_code(self):
        """
        从feedas的代码中获取过滤原因和过滤id的对应关系，强依赖代码
        """
        #cmd_str = "wget ftp://cp01-forum-spam21.cp01.baidu.com:/home/work/zhangqian24/coke_code/feedas_thread_data.h"
        cmd_str = "wget hdc-im.baidu.com:/home/nfs/ecom_im/nativeqa/feedas_thread_data.h"
        os.popen(cmd_str)
        
        file_path = "feedas_thread_data.h"
        
        filter_list = []
        start_point = False
        with open(file_path) as filter_file:
            while 1:
                line = filter_file.readline()
                line = line.strip("\n")
                if not line:
                    continue
                
                if 'enum adv_filter_type' in line:
                    start_point = True
                    continue
                
                if 'ADV_FILTER_COUNT' in line:
                    start_point = False
                    break

                if start_point:
                    line = line.strip(",")
                    line_list = line.split("=")
                    
                    filter_reason = line_list[0].split("_NUM")[0].strip()
                    filter_list.append(filter_reason)
  
        self.filter_list = filter_list
        
        cmd_str = "rm -rf %s" % file_path
        os.popen(cmd_str)
    
    def get_all_sid_filter_info(self):
        """获取日志中全部广告过程信息"""
        print "Start get all sid in notice"
        sid_list = self.get_all_sid_in_notice()
        
        print "sid_list:", sid_list
        print "Start find all sid adv info"

        for sid in sid_list:
            self.find_adv_info_by_sid(sid)
         
    def get_all_sid_in_notice(self):
        """获取当前notice路径文件中的全部sid"""
        sid_list = []
        sid_match = "NOTICE(.*)feedas(.*)s=(.*) bd=(.*)" 

        with open(self.notice_path) as nf:
            while 1:
                line = nf.readline()
                line = line.strip()

                if not line:
                    break
                
                needs = re.match(sid_match, line)
                if not needs:
                    continue
                
                sid = needs.group(3)
                sid_list.append(sid)
        
        return sid_list 
             
    def find_adv_info_by_sid(self, sid):
        """
        Desc:
            find adv info by sid
        Argus:
            sid: search_id
        """    
        print "================================sid[%s]=========================" % sid
        self.find_ori_adv_info_by_sid(sid, self.notice_path)

        filter_info_num = self.find_all_filter_log_by_sid(sid)
        if filter_info_num == 0:
            print "sid[%s] filter info NOT FOUND in '%s'" % (sid, self.log_path)

        print "====================================end======================================="
        print "\n"
        
    def _get_notice_split(self, ori_str, split_tag):
        if split_tag in ori_str:
            new_list = ori_str.split(split_tag)
        else:
            new_list = [ori_str]
        
        return new_list
         
    def find_ori_adv_info_by_sid(self, sid, notice_log):
        """
        Desc:
            在notice日志中获得广告原始队列长度和广告漏斗
        Argus:
            sid:请求id
            notice_log：notice日志的路径
        Return：
            found_sid_num
        """
        adv_match = "NOTICE(.*)feedas(.*)s=%s bd=(.*)src=(.*), cmatch(.*)feedbs_adv_num=\((.*)\) bs_ip=(.*)\
idea=\((.*)\) usr(.*)res=\((.*)\) winfo(.*)pamixer_adv_num=(.*) pamixer_ip(.*)" % sid
        
        found_sid_num = 0
        ori_adv_num = 0

        if not os.path.exists(notice_log):
            print "notice_file[%s] NOT FOUND" % notice_log
            return found_sid_num

        with open(notice_log) as nl:
            while 1:
                line = nl.readline()
                line.strip()

                if not line:
                    break

                needs = re.match(adv_match, line)              
                if not needs:
                    continue
                
                found_sid_num = found_sid_num + 1

                src_str = needs.group(4)
                res_str = needs.group(10).replace(",", "")
                ideaid_str = needs.group(8)

                src_list = self._get_notice_split(src_str, ",")
                res_list = self._get_notice_split(res_str, ")(")
                ideaid_list = self._get_notice_split(ideaid_str, ")(")
                
                print "the %sth time found sid[%s]" % (found_sid_num, sid)
                
                print "src result info:"
                
                for i in range(len(src_list)):
                    print "src_id[%s]: res_adv_num[%s], ideaid_list:%s" \
                            % (src_list[i], res_list[i], ideaid_list[i])

                feedbs_adv_str = needs.group(6)
                
                if "|" in feedbs_adv_str:
                    feedbs_adv_num = int(feedbs_adv_str.split("|")[0])
                else:
                    feedbs_adv_num = int(feedbs_adv_str)                
                pamixer_adv_num = int(needs.group(12))
                ori_adv_num = feedbs_adv_num + pamixer_adv_num
                
        
        if found_sid_num > 0:
            if found_sid_num > 1:
                print "use last sid notice info"

            adv_info = "[%s] ori_adv_num is [%s], feedbs_adv_num=%s, pamixer_adv_num=%s." \
                        % (sid, ori_adv_num, feedbs_adv_num, pamixer_adv_num)         
            print adv_info
   
        else:
            print "sid=%s NOT FOUND in [%s]. Please request again." % (sid, notice_log)
        
        return found_sid_num, ori_adv_num

    def find_all_filter_log_by_sid(self, sid):
        """查找某个请求id的全部过滤信息"""
 
        filter_match = "DEBUG:(.*)feedas(.*)\[s=%s\]\[(.*)feedas_adv_data.h\]\
\[(.*)\]\[delete_adv\] delete adv\[(.*)\], reason\[(.*)\](.*)" % sid
        
        filter_info_num = 0
        with open(self.log_path) as lf:
            while 1:
                line = lf.readline()
                
                if not line:
                    break

                line = line.strip()            
                filter_needs = re.match(filter_match, line)
                
                if not filter_needs:
                    continue
                
                adv_idea = filter_needs.group(5)
                filter_index = int(filter_needs.group(6))
                 
                adv_filter_reason =  self.filter_list[filter_index]

                filter_info_num = filter_info_num + 1
                print "adv ideaid[%s] filter by [%s]" % (adv_idea, adv_filter_reason)
        
        return filter_info_num                


def usage():
    """
    show filter usage
    """
    print """*************************************************************************
usage: python coke_stub.py [-h] [-v] [-s SEARCH_ID] [-p LOG_PATH]

optional arguments:
            -h           show this help message and exit
            -s SEARCH_ID
                         get adv_info by sid; if not argus. DEFAULT: ALL SID
            -p LOG_PATH
                         get filter info from LOG_PATH. DEFAULT:'./log/'
***************************************************************************************

question or suggestion: zhangqian24@baidu.com

"""

    sys.exit(1)


def main():
    """Get filter info for feedas"""                
    
    all_log_path = './log/'
    sid = "ALL"
    
    if len(sys.argv) <= 1: 
        print "no argus, use default argus"
        log_path = os.path.join(all_log_path, "feedas.log.wf")
        notice_path = os.path.join(all_log_path, "feedas.log")
        
        print "notice log:", notice_path
        print "warning log:", log_path

        ff = FeedasFilter(log_path, notice_path)
        ff.get_all_sid_filter_info()
        sys.exit(1)

    try:
        options, args = getopt.getopt(sys.argv[1:], "hs:p:")
    except getopt.GetoptError:
        usage()
    
    for opt, arg in options:
        if opt == '-h':
            usage()
        elif opt == '-s':
            print arg
            sid = arg
        elif opt == '-p':
            all_log_path = arg
        else:
            print "This argus is not support: ", opt
            usage()
   
    log_path = os.path.join(all_log_path, 'feedas.log.wf')
    notice_path = os.path.join(all_log_path, 'feedas.log')
    
    if not os.path.exists(log_path):
        print "warning_file[%s] NOT FOUND" % log_path
        usage()

    print "notice log:", notice_path
    print "warning log:", log_path
        
    ff = FeedasFilter(log_path, notice_path)
    if sid == 'ALL':
        ff.get_all_sid_filter_info()
    else:
        print sid
        ff.find_adv_info_by_sid(sid)
    

if __name__ == "__main__":
    main()
