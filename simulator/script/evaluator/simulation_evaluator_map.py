############################################################################
 #
 # Copyright (c) 2016 Baidu.com, Inc. All Rights Reserved
 #
 ###########################################################################
"""
 This script support simple evalution
 wuyang03

"""

import sys

#req_schemas = ['logid', 'timestamp', 'src_id', 'cmatch', 'req_num', 'ovlexp_id_list', 'dt_age_id', 'dt_gender_id', 'pid', 'cid', 'nettype', 'os_id', 'res_num']
#ad_schemas = ['user_id', 'plan_id', 'unit_id', 'winfo_id', 'idea_id', 'word_id', 'bid', 'minbid', 'ori_bid', 'bsq_value', 'is_authentic_q', 'ctrq', 'orig_ctrq', 'pricesort_q', 'price', 'vcg_reverse_price', 'rank', 'match_type', 'word_type', 'ad_flag', 'filter_id']

cmatch_list = ['545']

eval_dict = {}
eval_dict['total'] = {}
eval_dict['total']['pv'] = 0
eval_dict['total']['epv'] = 0
eval_dict['total']['show'] = 0
eval_dict['total']['orictr'] = 0
eval_dict['total']['ctr'] = 0
eval_dict['total']['psq'] = 0
eval_dict['total']['ocharge'] = 0
eval_dict['total']['charge'] = 0
eval_dict['total']['pcharge'] = 0
eval_dict['total']['ocpm'] = 0
eval_dict['total']['cpm'] = 0
eval_dict['total']['pcpm'] = 0

for line in sys.stdin:
    line = line[:-1]
    flds = line.split('\t=\t')
    if len(flds) < 2:
        continue
    req_info = flds[0]
    simu_ad_info = flds[1]
    #print req_info
    req_flds = req_info.split('|=|')
    logid = req_flds[0]
    cmatch = req_flds[3].split('#')[0]
    if cmatch not in cmatch_list:
        continue
    req_num = req_flds[4].split('#')[0]
    res_num = req_flds[12].split('#')[0]
    #print cmatch, req_num, res_num
    ###
    simu_ad_list = simu_ad_info.split('#=#')
    simu_ad_output_list = []
    simu_ad_price_output_list = []
    simu_ad_rank_output_list = []
    simu_ad_oribid_output_list = []
    simu_ad_ctr_output_list = []
    simu_ad_orictr_output_list = []
    simu_ad_priceq_output_list = []
    flag = 0
    ###merge_ad
    for ad in simu_ad_list:
        if ad == '' or ad == '\t':
            continue
        ad_flds = ad.split('|=|')
        if len(ad_flds) < 30:
            flag = 1
            break
        user_id = ad_flds[0]
        idea_id = ad_flds[4]
        bid     = ad_flds[6]
        oribid  = ad_flds[8]
        ctrq    = ad_flds[11]
        orictr  = ad_flds[12]
        priceq   = ad_flds[13]
        price   = ad_flds[14]
        rank    = ad_flds[16]
        flt_id  = ad_flds[20]
        if flt_id == 'flt=0':
            simu_ad_output_list.append(idea_id)
            simu_ad_rank_output_list.append(rank)
            simu_ad_oribid_output_list.append(oribid.split('=')[1])
            simu_ad_ctr_output_list.append(ctrq.split('=')[1])
            simu_ad_orictr_output_list.append(orictr.split('=')[1])
            simu_ad_priceq_output_list.append(priceq.split('=')[1])
            simu_ad_price_output_list.append(price.split('=')[1])
    if flag == 1:
        continue

    ###total
    eval_dict['total']['pv'] += 1
    if len(simu_ad_output_list) > 0:
        eval_dict['total']['epv'] += 1
        eval_dict['total']['show'] += len(simu_ad_output_list)
    for i in range(len(simu_ad_output_list)):
        orictr = float(simu_ad_orictr_output_list[i]) 
        ctr    = float(simu_ad_ctr_output_list[i])
        psq    = float(simu_ad_priceq_output_list[i]) 
        price  = float(simu_ad_price_output_list[i])
        bid    = float(simu_ad_oribid_output_list[i])
        eval_dict['total']['orictr'] += orictr / 1000000
        eval_dict['total']['ctr'] += ctr / 1000000
        eval_dict['total']['psq'] += psq / 1000000
        eval_dict['total']['ocharge'] += orictr / 1000000 * price
        eval_dict['total']['charge'] += ctr / 1000000 * price
        eval_dict['total']['pcharge'] += psq / 1000000 * price
        eval_dict['total']['ocpm'] += orictr / 1000000 * bid
        eval_dict['total']['cpm'] += ctr / 1000000 * bid
        eval_dict['total']['pcpm'] += psq / 1000000 * bid
        rank = simu_ad_rank_output_list[i]
        if rank not in eval_dict:
            eval_dict[rank] = {}
            eval_dict[rank]['show'] = 0
            eval_dict[rank]['orictr'] = 0
            eval_dict[rank]['ctr'] = 0
            eval_dict[rank]['psq'] = 0
            eval_dict[rank]['ocharge'] = 0
            eval_dict[rank]['charge'] = 0
            eval_dict[rank]['pcharge'] = 0
            eval_dict[rank]['ocpm'] = 0
            eval_dict[rank]['cpm'] = 0
            eval_dict[rank]['pcpm'] = 0
        eval_dict[rank]['show'] += 1
        eval_dict[rank]['orictr'] += orictr / 1000000
        eval_dict[rank]['ctr'] += ctr / 1000000
        eval_dict[rank]['psq'] += psq / 1000000
        eval_dict[rank]['ocharge'] += orictr / 1000000 * price
        eval_dict[rank]['charge'] += ctr / 1000000 * price
        eval_dict[rank]['pcharge'] += psq / 1000000 * price
        eval_dict[rank]['ocpm'] += orictr / 1000000 * bid
        eval_dict[rank]['cpm'] += ctr / 1000000 * bid
        eval_dict[rank]['pcpm'] += psq / 1000000 * bid
        
print '%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s' % (
        'total', 
        eval_dict['total']['pv'], 
        eval_dict['total']['epv'], 
        eval_dict['total']['show'], 
        eval_dict['total']['orictr'], 
        eval_dict['total']['ctr'], 
        eval_dict['total']['psq'], 
        eval_dict['total']['ocharge'], 
        eval_dict['total']['charge'], 
        eval_dict['total']['pcharge'], 
        eval_dict['total']['ocpm'],
        eval_dict['total']['cpm'],
        eval_dict['total']['pcpm'])
for rank in eval_dict:
    if rank != 'total':
        print '%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s' % (
                rank, 
                eval_dict[rank]['show'], 
                eval_dict[rank]['orictr'], 
                eval_dict[rank]['ctr'], 
                eval_dict[rank]['psq'],
                eval_dict[rank]['ocharge'], 
                eval_dict[rank]['charge'],
                eval_dict[rank]['pcharge'], 
                eval_dict[rank]['ocpm'],
                eval_dict[rank]['cpm'],
                eval_dict[rank]['pcpm'])
