import sys
import os
from datetime import datetime, timedelta
# -*- coding: utf-8 -*-
# def load_mapping(mapping_file):
#     """加载 userid -> appsid 映射关系"""
#     userid_to_appsid = {}
#     with open(mapping_file, 'r') as f:
#         for line in f:
#             fields = line.strip().split()
#             if len(fields) >= 5:
#                 userid, appsid, trans_type = fields[0], fields[1], fields[4]
#                 userid_to_appsid[userid] = (appsid, trans_type)
#     print(f"Loaded {len(userid_to_appsid)} userid to (appsid, trans_type) mappings.")
#     return userid_to_appsid

def remove_old_files(directory, days=30):
    """删除指定目录中超过指定天数的文件"""
    now = datetime.now()
    cutoff_date = now - timedelta(days=days)

    for filename in os.listdir(directory):
        # 假设文件名中包含日期信息，格式为_YYYYMMDD，例如result_20230101.txt
        try:
            # 提取日期部分
            date_str = filename.split('_')[-1].split('.')[0]  # 假设日期在文件名的最后一部分
            file_date = datetime.strptime(date_str, '%Y%m%d')

            # 如果文件日期早于截止日期，则删除文件
            if file_date < cutoff_date:
                file_path = os.path.join(directory, filename)
                if os.path.isfile(file_path):
                    print(f"Removing old file: {file_path}")
                    os.remove(file_path)

        except (IndexError, ValueError) as e:
            # 如果文件名不符合预期格式，跳过该文件
            print(f"Skipping file {filename}: {e}")


def load_mapping(mapping_file):
    """加载 userid -> appsid 映射关系"""
    userid_to_appsid = {}
    with open(mapping_file, 'r') as f:
        for line_number, line in enumerate(f, 1):
            fields = line.strip().split()
            if len(fields) >= 3:
                userid, appsid = fields[0], fields[1]
                fields.extend([None] * (5 - len(fields)))  # 用 None 填充缺失的列
                trans_type = fields[4] if fields[4] else ""
                if userid and appsid:
                    userid_to_appsid[userid] = (appsid, trans_type)
    print(f"Loaded {len(userid_to_appsid)} userid to (appsid, trans_type) mappings.")
    return userid_to_appsid

def load_divide_factor(divide_factor_file):
    """加载 divide_factor.txt 数据"""
    divide_data = {}
    with open(divide_factor_file, 'r') as f:
        for line in f:
            fields = line.strip().split()
            if len(fields) >= 5:
                type_, tu, dspid, tecpm, tac = fields
                key = f"{tu}_{dspid}"
                divide_data[key] = {
                    "type": int(type_),
                    "tecpm": float(tecpm),
                    "tac": float(tac)
                }
    print(f"Loaded {len(divide_data)} divide factors.")
    return divide_data

def extract_userid_from_iaa(iaa_file, userid_to_appsid, output_file):
    """从合并后的 iaa.xx 文件中提取 deviceid 和对应的 appsid"""
    with open(iaa_file, 'r') as infile, open(output_file, 'w') as outfile:

        for line in infile:
            # 按空格分隔每一行，提取第二列（userid）和第一列（deviceid）和第三列(trans_type)
            fields = line.strip().split()  # 假设列是通过空格分隔
            if len(fields) >= 3:
                deviceid = fields[0]  # 第一列
                userid = fields[1]     # 第二列
                trans_type = fields[2] # 第三列

                # 查找对应的 appsid
                if userid in userid_to_appsid and trans_type == userid_to_appsid[userid][1]:
                    appsid = userid_to_appsid[userid][0]
                    # 将 deviceid 和 appsid 写入输出文件
                    outfile.write(f"{deviceid},{appsid}\n")

    print(f"Generated appsid output in {output_file}.")


def filter_lu_tu_data(merged_file, appsid_file, output_file):
    """根据 appsid_output.txt 筛选 LU_TU 数据"""
    valid_entries = set()

    # 加载 appsid_file 中的 deviceid 和 appsid 到 valid_entries 集合
    with open(appsid_file, 'r') as f:
        for line in f:
            fields = line.strip().split(',')
            if len(fields) >= 2:  # 确保有足够的列
                deviceid = fields[0]  # 第一列为 deviceid
                appsid = fields[1]     # 第二列为 appsid
                valid_entries.add((deviceid, appsid))  # 使用元组存储 deviceid 和 appsid

    with open(merged_file, 'r') as infile, open(output_file, 'w') as outfile:
        for line in infile:
            # 逐行读取文件内容，去除首尾空格或换行符，并按空格分割成字段列表
            fields = line.strip().split()  # 使用 split()，默认按空格分隔

            # 确保行中至少有 10 列
            if len(fields) >= 10:
                lu_tu_deviceid = fields[4]  # LU_TU 数据中的 device_id_v2 (第 5 列)
                lu_tu_appsid = fields[3]      # LU_TU 数据中的 appsid (第 4 列)

                # 检查是否在 valid_entries 集合中
                if (lu_tu_deviceid, lu_tu_appsid) in valid_entries:
                    # 从指定的列中提取数据
                    selected_fields = [
                        fields[0],  # event_day
                        fields[1],  # event_hour
                        fields[2],  # dspid (第 3 列)
                        fields[3],  # appsid (第 4 列)
                        #fields[4],  # device_id_v2 (第 5 列)
                        fields[5],  # tu (第 6 列)
                        fields[6],  # bes_tu_type (第 7 列)
                        fields[7],  # eshow (第 8 列)
                        fields[9]   # charge (第 10 列)
                    ]
                    # 用逗号连接选定的列，并写入输出文件
                    outfile.write(','.join(selected_fields) + '\n')

    print(f"Filtered LU_TU data saved to {output_file}.")

def load_dspid_mapping():
    """创建 dspid 的映射关系"""
    dspid_mapping = {
        10: {10},
        9: {9},
        4: {4, 1, 2, 3, 5, 6, 7, 8, 11, 12, 13, 14, 15, 16, 21, 102, 104, 105, 106,
            107, 110, 111, 112, 201, 996, 1000000, 6259945, 6260517, 6387032, 7179791,
            7394758, 7578262, 7747505, 9892926, 10841354, 19295005, 19733663, 19817878,
            21065320, 22325620, 23222605, 24350697, 24872615, 24914306, 25200774,
            26367764, 27658700, 27820981, 28680623, 29184586, 29184606, 29184623,
            29184636, 29760924, 31431804},
        1000: set()  # 用于匹配其他未列出的 dspid
    }
    return dspid_mapping

def map_dspid(filtered_dspid, dspid_mapping):
    """将 filtered_file 中的 dspid 映射到 divide_factor.txt 的 dspid"""
    for key, values in dspid_mapping.items():
        if int(filtered_dspid) in values:
            return key
    return 1000  # 如果找不到匹配项，归为 '其他'

def calculate_charge(filtered_file, divide_data, output_file, dspid_mapping):  
    """根据 divide_factor.txt 计算新的 charge, 并将汇总的 eshow, original_charge, 和 new_charge  
    以及 tecpm 和 tac 添加为新列保存结果。对于具有相同 event_day, event_hour, dspid, appsid, tu, bes_tu_type  
    的行，将它们的 eshow, original_charge, 和 new_charge 值进行汇总。  
    """  
    # 字典用于存储汇总数据  
    aggregated_data = {}  
  
    with open(filtered_file, 'r') as infile:  
        for line_number, line in enumerate(infile, 1):  
            items = line.strip().split(',')  

  
            # 确保每一行至少有 8 列  
            if len(items) < 8:  
                print(f"Skipping line {line_number}: Not enough columns -> {line.strip()}")  
                continue  
  
            # 提取数据  
            event_day, event_hour, dspidold, appsid, tu, bes_tu_type, eshow, original_charge = items  

            dspid = map_dspid(dspidold, dspid_mapping)
  
            # 生成键  
            key = (event_day, event_hour, dspid, appsid, tu, bes_tu_type)  
  
            # 转换数据类型  
            eshow = float(eshow)  
            original_charge = float(original_charge)  
  
            # 初始化或更新字典中的值  
            if key not in aggregated_data:  
                aggregated_data[key] = {  
                    "eshow_sum": 0.0,  
                    "original_charge_sum": 0.0,  
                    "new_charge_sum": 0.0,  
                    "tecpm": 0.0,    
                    "tac": 0.0,      
                }  
  
            # 提取或计算因子  
            if f"{tu}_{dspid}" in divide_data:  
                factor = divide_data[f"{tu}_{dspid}"]  
                aggregated_data[key]["tecpm"] = factor["tecpm"]  # 注意：这里假设所有具有相同key的行都有相同的tecpm和tac  
                aggregated_data[key]["tac"] = factor["tac"]  
             
                new_charge = original_charge * aggregated_data[key]["tac"] 
            else:
                continue
  
            # 更新汇总值  
            aggregated_data[key]["eshow_sum"] += eshow  
            aggregated_data[key]["original_charge_sum"] += original_charge  
            aggregated_data[key]["new_charge_sum"] += new_charge  


    with open(output_file, 'w') as outfile:  
        # 写入汇总数据  
        for key, values in aggregated_data.items():  
            # 将键元组转换为字符串列表  
            key_str_list = [str(k) for k in key]  
            # 将值的列表与键的字符串列表合并  
            output_list = key_str_list + [  
                f"{values['eshow_sum']:.2f}", f"{values['original_charge_sum']:.2f}",  
                f"{values['new_charge_sum']:.2f}", f"{values['tecpm']:.2f}", f"{values['tac']:.2f}"  
            ]  
            outfile.write('\t'.join(output_list) + '\n') 
  
    print(f"Final aggregated result saved to {output_file}.")


# def calculate_charge(filtered_file, divide_data, output_file, dspid_mapping):  
#     """根据 divide_factor.txt 计算新的 charge, 并将汇总的 eshow, original_charge, 和 new_charge  
#     以及 tecpm 和 tac 添加为新列保存结果。对于具有相同 event_day, event_hour, dspid, appsid, tu, bes_tu_type  
#     的行，将它们的 eshow, original_charge, 和 new_charge 值进行汇总。  
#     """  
#     # 字典用于存储汇总数据  
#     aggregated_data = {}  
  
#     with open(filtered_file, 'r') as infile:  
#         for line_number, line in enumerate(infile, 1):  
#             items = line.strip().split(',')  

#             # 确保每一行至少有 8 列  
#             if len(items) < 8:   
#                 continue  
  
#             # 提取数据  
#             event_day, event_hour, dspidold, appsid, tu, bes_tu_type, eshow, original_charge = items  

#             dspid = map_dspid(dspidold, dspid_mapping)
  
#             # 生成键  
#             key = (event_day, event_hour, dspid, appsid, tu, bes_tu_type)  
  
#             # 转换数据类型  
#             eshow = float(eshow)  
#             original_charge = float(original_charge)  
  
#             # 提取或计算因子  
#             if f"{tu}_{dspid}" in divide_data:  
#                 factor = divide_data[f"{tu}_{dspid}"]  
#                 tac = factor["tac"]
#                 tecpm = factor["tecpm"]
#             else:
#                 continue  # 跳过这一行

#             # 初始化或更新字典中的值  
#             if key not in aggregated_data:  
#                 aggregated_data[key] = {  
#                     "eshow_sum": 0.0,  
#                     "original_charge_sum": 0.0,  
#                     "new_charge_sum": 0.0,  
#                     "tecpm": 0.0,    
#                     "tac": 0.0,      
#                 }  

#             # 计算 new_charge
#             new_charge = original_charge * tac  # 使用从divide_data中获取的tac
             
#             # 更新汇总值  
#             aggregated_data[key]["eshow_sum"] += eshow  
#             aggregated_data[key]["original_charge_sum"] += original_charge  
#             aggregated_data[key]["new_charge_sum"] += new_charge  
#             aggregated_data[key]["tecpm"] = tecpm  # 因为tecpm假设相同，所以这里设置一次即可
#             aggregated_data[key]["tac"] = tac  # 更新tac值

#     with open(output_file, 'w') as outfile:  
#         # 写入汇总数据  
#         for key, values in aggregated_data.items():  
#             # 将键元组转换为字符串列表  
#             key_str_list = [str(k) for k in key]  
#             # 将值的列表与键的字符串列表合并  
#             output_list = key_str_list + [  
#                 f"{values['eshow_sum']:.2f}", f"{values['original_charge_sum']:.2f}",  
#                 f"{values['new_charge_sum']:.2f}", f"{values['tecpm']:.2f}", f"{values['tac']:.2f}"  
#             ]  
#             outfile.write('\t'.join(output_list) + '\n') 
  
#     print(f"Final aggregated result saved to {output_file}.")

def check_and_remove_file(file_path):
    """检查文件是否存在，如果存在则删除"""
    if os.path.exists(file_path):
        print(f"Removing existing file: {file_path}")
        os.remove(file_path)

def main():
    if len(sys.argv) != 7:
        print(f"Usage: {sys.argv[0]} <merged_lu_tu_file> <mapping_file> <divide_factor_file> <merged_iaa_file> <output_prefix><yesterday>")
        sys.exit(1)

    merged_lu_tu_file = sys.argv[1]
    mapping_file = sys.argv[2]
    divide_factor_file = sys.argv[3]
    merged_iaa_file = sys.argv[4]
    output_prefix = sys.argv[5]
    yesterday = sys.argv[6]

    # 设置要检查的目录
    output_directory = './output'
    remove_old_files(output_directory)

    # 加载 dspid 映射关系
    dspid_mapping = load_dspid_mapping()

    userid_to_appsid = load_mapping(mapping_file)
    divide_data = load_divide_factor(divide_factor_file)

    appsid_output_file = f"{output_prefix}_appsid_output_{yesterday}.txt"
    filtered_lu_tu_file = f"{output_prefix}_filtered_lu_tu_{yesterday}.txt"
    final_result_file = f"{output_prefix}_final_result_{yesterday}.txt"

    check_and_remove_file(appsid_output_file)
    check_and_remove_file(filtered_lu_tu_file)
    check_and_remove_file(final_result_file)

    extract_userid_from_iaa(merged_iaa_file, userid_to_appsid, appsid_output_file)
    filter_lu_tu_data(merged_lu_tu_file, appsid_output_file, filtered_lu_tu_file)
    calculate_charge(filtered_lu_tu_file, divide_data, final_result_file, dspid_mapping)

if __name__ == "__main__":
    main()
