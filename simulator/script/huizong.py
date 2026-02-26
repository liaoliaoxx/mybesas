#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: fuhuanrong
@copyright: Baidu Inc
@date: 2017.09.07
"""

import sys
#cmatch-rank-quotaname\tvalue\tparameter_name
eval_dict = {}
rand_cmatch = ''
rand_rank = ''
rand_quota_name = ''
for line in sys.stdin:
    line = line[:-1]
    flds = line.split('\t')
    parameter_name = flds[2]
    key = flds[0]
    value = flds[1]
    key_flds = key.split('-')
    cmatch = key_flds[0]
    rand_cmatch = cmatch
    rank = key_flds[1]
    rand_rank = rank
    quota_name = key_flds[2]
    rand_quota_name = quota_name

    if cmatch not in eval_dict:
        eval_dict[cmatch] = {}
    if rank not in eval_dict[cmatch]:
        eval_dict[cmatch][rank] = {}
    if quota_name not in eval_dict[cmatch][rank]:
        eval_dict[cmatch][rank][quota_name] = {}
    eval_dict[cmatch][rank][quota_name][parameter_name] = value
    

tmp_keys = "cmatch" + '\t' + 'rank' + '\t' + 'quota_name'
for parameter_name in sorted(eval_dict[rand_cmatch][rand_rank][rand_quota_name].keys()):
    tmp_keys += "\t" + str(parameter_name)
print tmp_keys

for cmatch, cmatch_value in eval_dict.items():
    for rank, rank_value in cmatch_value.items():
        for quota_name, quota_value in rank_value.items():
            tmp_str = cmatch + '\t' + rank + '\t' + quota_name
            for parameter_name in sorted(quota_value.keys()):
                tmp_str += "\t" + quota_value[parameter_name]
            print tmp_str
