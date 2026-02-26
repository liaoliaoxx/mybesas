############################################################################
#
# Copyright (c) 2017 Baidu.com, Inc. All Rights Reserved
#
###########################################################################




#!/home/work/local/python-2.7.1/bin/python

"""
 FileName:base_ue_parse.py 
 author: wubo01@baidu.com
 date : 20170722
"""

from UserDict import UserDict

class BaseUeCols(UserDict):
    """
     The helper class to parse an asp ad string easily
    """
    alias = {
        'showurl': 'url',
        'is_good_click': 'good_click',
        'is_bad_click': 'bad_click',    
    }
    data = {
    }

    def __init__(self, line=None):
        UserDict.__init__(self)
        self.refresh(line)

    def refresh(self, line=None):
        """init func"""

        self.data = {}
        if not line:
            self.data.clear()
            return -1

        cols = line.split('   ')

        if len(cols)<3:
            self.data.clear()
            return 1

        asp_showurl = cols[0].strip().split('\t')


        ubs_ue = cols[1].strip().split('\t')
        if len(ubs_ue)<7: 
            self.data.clear()
            return 2

        aries_data = cols[2].strip().split('\t')
        if len(aries_data)<14:
            self.data.clear()
            return 3


        self.data['url'] = asp_showurl[0]

        self.data['pn'] = ubs_ue[0]
        self.data['click_time_interval'] = ubs_ue[3]
        self.data['is_last_click'] = ubs_ue[4]
        self.data['good_click'] = ubs_ue[5] 
        self.data['bad_click'] = ubs_ue[6]
    
        self.data['query'] = aries_data[3]
        self.data['ip'] = aries_data[4]
        self.data['searchid'] = aries_data[6]
        self.data['cookie'] = aries_data[7]
        self.data['cmatch'] = aries_data[9]
        self.data['wmatch'] = aries_data[10]
        self.data['winfoid'] = aries_data[11]
        self.data['rank'] = aries_data[12]
        self.data['pid'] = aries_data[33]
        self.data['cid'] = aries_data[34]

        return 0

    def __getitem__(self, key):
        if key in self.alias:
            key = self.alias[key]

        if key in self.data:
            return self.data[key]
        
        if key not in self.data:
            raise KeyError

        return self.data[key]

if __name__ == "__main__":
    print 'a helper module to parse base_ue (user base experience) log line to columns'

