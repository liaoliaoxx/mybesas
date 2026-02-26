#!/bin/bash
. /etc/profile
export LANG="en_US.UTF-8"

# 配置目录和Hadoop客户端路径
XIAN_HADOOP='/home/disk1/mengyuwei/meng_program/hadoop-client/hadoop-client-xa/hadoop-client/hadoop/bin/hadoop'

# AFS 路径配置
BASE_DIR="/afs/cnw-xa-main.afs.baidu.com:9902/user/native-bes-ad/xujiaheng01/data/convert/20241016"  # 含有百度买量userid文件
MAPPING_FILE="/afs/cnw-xa-main.afs.baidu.com:9902/user/native-bes-ad/xujiaheng01/data/wz/zongkong/baseinfo.new"  # userid->appsid映射
LU_TU_AFS_PATH="afs://xiangshan.afs.baidu.com:9902/user/turinghtap/xserver/dsp_iaa_eshow_cpm/20241016"  # 按小时数据目录 sql产出的文件
DIVIDE_FACTOR_FILE="/home/disk1/mengyuwei/fanxiaoyu01/tu_dsp_divide_factor.txt"  # tac系数文件

# 本地文件路径
OUTPUT_FILE="./appsid_output.txt"
FILTERED_LU_TU_FILE="./filtered_lu_tu.txt"
FINAL_OUTPUT_FILE="./final_result.txt"

# 创建临时目录和文件
TEMP_DIR=$(mktemp -d)
TEMP_MAP_FILE="$TEMP_DIR/temp_map.txt"
TEMP_RESULT_FILE="$TEMP_DIR/temp_result.txt"
TEMP_DIVIDE_DATA="$TEMP_DIR/temp_divide_data.txt"
MERGED_LU_TU_FILE="$TEMP_DIR/merged_lu_tu_data.txt"

# 下载 LU_TU_AFS_PATH 数据并合并每小时目录的数据文件
echo "Downloading and merging LU_TU data..."
$XIAN_HADOOP fs -get "$LU_TU_AFS_PATH" "$TEMP_DIR/lu_tu_data"

# 遍历每小时目录并合并数据文件
for hour in $(seq -w 0 23); do
  DATA_FILE="$TEMP_DIR/lu_tu_data/$hour/60/data/dsp_iaa_eshow_cpm.data"  # 数据文件路径
  if [ -f "$DATA_FILE" ]; then
    echo "Processing $DATA_FILE..."
    
    # 逐行读取数据文件并检查列数
    while IFS=$'\t' read -r _day _hour dspid appsid deviceid tu bes_tu_type eshow adcpm charge; do
      
      # 检查列数是否为 10 列
      column_count=$(echo -e "$_day\t$_hour\t$dspid\t$appsid\t$deviceid\t$tu\t$bes_tu_type\t$eshow\t$adcpm\t$charge" | awk -F'\t' '{print NF}')
      if [ "$column_count" -ne 10 ]; then
        echo "Skipping line: Incorrect column count ($column_count) in $DATA_FILE"
        continue  # 跳过列数不正确的行
      fi

      # 打印当前处理的列和对应的值
      echo "Processing line: day=$_day, hour=$_hour, dspid=$dspid, appsid=$appsid, deviceid=$deviceid, tu=$tu, bes_tu_type=$bes_tu_type, eshow=$eshow, ad_cpm=$adcpm, charge=$charge"

      # 将处理后的数据追加到合并文件中
      echo -e "$_day\t$_hour\t$dspid\t$appsid\t$deviceid\t$tu\t$bes_tu_type\t$eshow\t$adcpm\t$charge" >> "$MERGED_LU_TU_FILE"
    done < "$DATA_FILE"
  else
    echo "Warning: $DATA_FILE not found."  # 如果数据文件不存在，打印警告信息
  fi
done

# 检查合并后的数据文件是否存在
if [ ! -s "$MERGED_LU_TU_FILE" ]; then
  echo "Error: No valid data merged from hourly files."
  exit 1
fi

# 处理 BASE_DIR 中的 iaa.xx 文件，提取第三列的 userid
echo "Extracting userid from the third column of iaa.xx files..."
for hour in $(seq -w 0 23); do
  IAA_FILE="$BASE_DIR/$hour/iaa.$hour"
  if [ -f "$IAA_FILE" ]; then
    # 提取第三列的 userid 并追加到 TEMP_RESULT_FILE
    awk '{print $3}' "$IAA_FILE" >> "$TEMP_RESULT_FILE"
  else
    echo "Warning: $IAA_FILE not found."
  fi
done

# 生成 appsid_output.txt
echo "Generating appsid_output.txt..."
awk '{print $1, $2}' "$MAPPING_FILE" > "$TEMP_MAP_FILE"

awk -v map_file="$TEMP_MAP_FILE" '
BEGIN {
  while (getline < map_file) {
    userid_to_appsid[$1] = $2  # 加载映射关系
  }
}
{ if ($1 in userid_to_appsid) print userid_to_appsid[$1] }' "$TEMP_RESULT_FILE" | sort -u > "$OUTPUT_FILE"
echo "Processed appsid data saved to $OUTPUT_FILE."


# 根据 appsid_output.txt 筛选 LU_TU 数据
echo "Filtering LU_TU data based on appsid..."
awk -v appsid_file="$OUTPUT_FILE" '
BEGIN {
  while (getline < appsid_file) {
    valid_appsid[$1] = 1
  }
}
{ if ($4 in valid_appsid) print $3, $4, $5, $6, $7, $8, $10 }' FS='\t' OFS=',' "$MERGED_LU_TU_FILE" > "$FILTERED_LU_TU_FILE"
echo "Filtered data saved to $FILTERED_LU_TU_FILE."

# 加载和处理 divide_factor.txt 数据
echo "Loading divide factor data..."
awk '
BEGIN { FS = OFS = "," }
{
  key = $2 "_" $3
  type[key] = $1
  tecpm[key] = $4
  tac[key] = $5
}' "$DIVIDE_FACTOR_FILE" > "$TEMP_DIVIDE_DATA"

# 根据 divide_factor.txt 计算 charge 并保存结果
echo "Calculating charge..."
awk -v divide_data="$TEMP_DIVIDE_DATA" '
BEGIN {
  FS = OFS = ","
  while (getline < divide_data) {
    split($1, keys, "_")
    tu_dspid = keys[1] "_" keys[2]
    divide_type[tu_dspid] = $2
    tecpm[tu_dspid] = $3
    tac[tu_dspid] = $4
  }
}
{
  key = $4 "_" $1
  if (key in divide_type) {
    if (divide_type[key] == "bidding") {
      charge = $7 * tac[key]
    } else if (divide_type[key] == "pd") {
      charge = $6 * tecpm[key] * tac[key]
    }
    print $1, $2, $3, $4, $5, $6, charge
  }
}' "$FILTERED_LU_TU_FILE" > "$FINAL_OUTPUT_FILE"
echo "Final result saved to $FINAL_OUTPUT_FILE."

# 清理临时文件
rm -rf "$TEMP_DIR"
echo "Temporary files cleaned up."
