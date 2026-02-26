############################################################################
#
# Copyright (c) 2017 Baidu.com, Inc. All Rights Reserved
#
###########################################################################


"""
 This script support simple demo for parser
 wubo01
"""

#!/home/work/local/python-2.7.1/bin/python




import base_ue_parser 
import sys

base_ue_line = BaseUeCols()



for line in sys.stdin:
    if not line:
        break

    if not base_ue_line.refresh(line):
        showurl = base_ue_line['url']


        click_time_interval = base_ue_line['click_time_interval']
        is_last_click = int(base_ue_line['is_last_click'])
        is_good_click = int(base_ue_line['is_good_click'])
        is_bad_click = int(base_ue_line['is_bad_click'])

        query = base_ue_line['query']
        cookie = base_ue_line['cookie']

        print "%s\t%d\t%d\t%d" % (showurl, is_last_click, is_good_click, is_bad_click)
    
