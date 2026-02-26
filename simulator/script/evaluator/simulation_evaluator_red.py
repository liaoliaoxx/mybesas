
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



eval_dict = {}

for line in sys.stdin:
    line = line[:-1]
    flds = line.split('\t')
    tag         = flds[0]
    if tag == 'total':
        simu_pv     = flds[1]
        simu_epv    = flds[2]
        simu_show   = flds[3]
        simu_orictr = flds[4]
        simu_ctr    = flds[5]
        simu_psq    = flds[6]
        simu_ocharge= flds[7]
        simu_charge = flds[8]
        simu_pcharge= flds[9]
        simu_ocpm   = flds[10]
        simu_cpm    = flds[11]
        simu_pcpm   = flds[12]
        if tag not in eval_dict:
            eval_dict[tag] = {}
            eval_dict[tag]['pv'] = 0
            eval_dict[tag]['epv'] = 0
            eval_dict[tag]['show'] = 0
            eval_dict[tag]['orictr'] = 0
            eval_dict[tag]['ctr'] = 0
            eval_dict[tag]['psq'] = 0
            eval_dict[tag]['ocharge'] = 0
            eval_dict[tag]['charge'] = 0
            eval_dict[tag]['pcharge'] = 0
            eval_dict[tag]['ocpm'] = 0
            eval_dict[tag]['cpm'] = 0
            eval_dict[tag]['pcpm'] = 0
        eval_dict[tag]['pv'] += float(simu_pv)
        eval_dict[tag]['epv'] += float(simu_epv)
        eval_dict[tag]['show'] += float(simu_show)
        eval_dict[tag]['orictr'] += float(simu_orictr)
        eval_dict[tag]['ctr'] += float(simu_ctr)
        eval_dict[tag]['psq'] += float(simu_psq)
        eval_dict[tag]['ocharge'] += float(simu_ocharge)
        eval_dict[tag]['charge'] += float(simu_charge)
        eval_dict[tag]['pcharge'] += float(simu_pcharge)
        eval_dict[tag]['ocpm'] += float(simu_ocpm)
        eval_dict[tag]['cpm'] += float(simu_cpm)
        eval_dict[tag]['pcpm'] += float(simu_pcpm)
    else:
        simu_show   = flds[1]
        simu_orictr = flds[2]
        simu_ctr    = flds[3]
        simu_psq    = flds[4]
        simu_ocharge= flds[5]
        simu_charge = flds[6]
        simu_pcharge= flds[7]
        simu_ocpm   = flds[8]
        simu_cpm    = flds[9]
        simu_pcpm   = flds[10]
        if tag not in eval_dict:
            eval_dict[tag] = {}
            eval_dict[tag]['show'] = 0
            eval_dict[tag]['orictr'] = 0
            eval_dict[tag]['ctr'] = 0
            eval_dict[tag]['psq'] = 0
            eval_dict[tag]['ocharge'] = 0
            eval_dict[tag]['charge'] = 0
            eval_dict[tag]['pcharge'] = 0
            eval_dict[tag]['ocpm'] = 0
            eval_dict[tag]['cpm'] = 0
            eval_dict[tag]['pcpm'] = 0
        eval_dict[tag]['show'] += float(simu_show)
        eval_dict[tag]['orictr'] += float(simu_orictr)
        eval_dict[tag]['ctr'] += float(simu_ctr)
        eval_dict[tag]['psq'] += float(simu_psq)
        eval_dict[tag]['ocharge'] += float(simu_ocharge)
        eval_dict[tag]['charge'] += float(simu_charge)
        eval_dict[tag]['pcharge'] += float(simu_pcharge)
        eval_dict[tag]['ocpm'] += float(simu_ocpm)
        eval_dict[tag]['cpm'] += float(simu_cpm)
        eval_dict[tag]['pcpm'] += float(simu_pcpm)
        
format_str = '%-6s\t' * 9
data_format_str = '%s\t' + '%-8.4f\t' * 8
print format_str % ('total', 'cpm1', 'ctr2', 'acp', 'acb', 'pbr', 'pvr', 'asn', 'pvr*asn')
print data_format_str % (
        'total',
        eval_dict['total']['ocharge']/eval_dict['total']['pv']*10, 
        eval_dict['total']['orictr']/eval_dict['total']['show'], 
        eval_dict['total']['ocharge']/eval_dict['total']['orictr'],
        eval_dict['total']['ocpm']/eval_dict['total']['orictr'],
        eval_dict['total']['ocharge']/eval_dict['total']['ocpm'],
        eval_dict['total']['epv']/eval_dict['total']['pv'],
        eval_dict['total']['show']/eval_dict['total']['epv'],
        eval_dict['total']['show']/eval_dict['total']['pv']
        )

format_str = '%-6s\t' * 9
data_format_str = '%s\t' + '%-8.4f\t' * 8
print format_str % ('rank', 'cpm2', 'ctr2', 'acp', 'acb', 'pbr', 'show', 'clk', 'charge')
for rank in sorted(eval_dict.keys()):
    if rank != 'total':
        print data_format_str % (
        rank,
        eval_dict[rank]['ocharge']/eval_dict[rank]['show']*10, 
        eval_dict[rank]['orictr']/eval_dict[rank]['show'], 
        eval_dict[rank]['ocharge']/eval_dict[rank]['orictr'],
        eval_dict[rank]['ocpm']/eval_dict[rank]['orictr'],
        eval_dict[rank]['ocharge']/eval_dict[rank]['ocpm'],
        eval_dict[rank]['show'],
        eval_dict[rank]['orictr'],
        eval_dict[rank]['ocharge'])

        
format_str = '%-6s\t' * 13
data_format_str = '%s\t' + '%-10.2f\t' * 12
print format_str % ('total', 'pv', 'epv', 'show', 'orictr', 'ctr', 
        'psq', 'ocharge', 'charge', 'pcharge', 'ocpm', 'cpm', 'pcpm')
print data_format_str % ('total', eval_dict['total']['pv'], 
        eval_dict['total']['epv'], eval_dict['total']['show'], 
        eval_dict['total']['orictr'], eval_dict['total']['ctr'], 
        eval_dict['total']['psq'], eval_dict['total']['ocharge'], 
        eval_dict['total']['charge'], eval_dict['total']['pcharge'], 
        eval_dict['total']['ocpm'],
        eval_dict['total']['cpm'],
        eval_dict['total']['pcpm'])
