#!/bin/bash
. /etc/profile
export LANG="en_US.UTF-8"

# 配置目录和Hadoop客户端路径
XIAN_HADOOP='/home/disk1/mengyuwei/meng_program/hadoop-client/hadoop-client-xa/hadoop-client/hadoop/bin/hadoop'

DATE=$(date '+%Y%m%d')
yesterday=$(date -d "yesterday" +"%Y%m%d")

# 检查是否传入日期参数
if [ $# -eq 1 ]; then
    # 如果传入了参数，使用传入的日期
    INPUT_DATE=$1

    # 验证日期格式 (确保是 YYYYMMDD 格式)
    if ! [[ $INPUT_DATE =~ ^[0-9]{8}$ ]]; then
        echo "Error: Invalid date format. Please use YYYYMMDD."
        exit 1
    fi

    # 使用传入的日期，而不改变 YESTERDAY 变量
    YESTERDAY=$INPUT_DATE
else
    # 没有传入参数，使用昨天的日期
    YESTERDAY=$yesterday
fi

# 计算30天前的日期
DATE_30_DAYS_AGO=$(date -d "-30 days" '+%Y%m%d')

# 目录路径
OLD_TEMP_DIR=$(pwd)/data/$DATE_30_DAYS_AGO

# 检查并删除30天前的文件
if [ -d "$OLD_TEMP_DIR" ]; then
    echo "Deleting temporary files from 30 days ago..."
    rm -rf "$OLD_TEMP_DIR"
    echo "Files from $DATE_30_DAYS_AGO have been deleted."
else
    echo "No files found from 30 days ago to delete."
fi


# AFS 路径配置
BASE_DIR="afs://cnw-xa-main.afs.baidu.com:9902/user/native-bes-ad/xujiaheng01/data/convert/$YESTERDAY" # userid、deviceid 百度买量人群
MAPPING_FILE="afs://cnw-xa-main.afs.baidu.com:9902/user/native-bes-ad/xujiaheng01/data/wz/zongkong/baseinfo.new" # userid、appsid
LU_TU_AFS_PATH="afs://xiangshan.afs.baidu.com:9902/user/turinghtap/xserver/dsp_iaa_eshow_cpm/$YESTERDAY" # sql产出 deviced、appsid


# 本地临时文件路径
TEMP_DIR=$(pwd)/data/$YESTERDAY

if [ -d "$TEMP_DIR" ]; then
    echo "Cleaning up existing temporary files..."
    rm -rf "$TEMP_DIR"
fi
mkdir -p "$TEMP_DIR"

DIVIDE_FACTOR_FILE="$TEMP_DIR/tu_dsp_divide_factor.txt" # tac 系数 tu、dspid
BASE_LOCAL="$TEMP_DIR/base_dir"
LU_TU_LOCAL="$TEMP_DIR/lu_tu_data"
MAPPING_LOCAL="$TEMP_DIR/mapping_file.txt"
MERGED_IAA_FILE="$TEMP_DIR/merged_userid.txt"
MERGED_LU_TU_FILE="$TEMP_DIR/merged_lu_tu_data.txt"


# 下载 BASE_DIR 数据
echo "Downloading BASE_DIR data..."
$XIAN_HADOOP fs -get "$BASE_DIR" "$BASE_LOCAL"
if [ $? -ne 0 ]; then
  echo "Error: Failed to download BASE_DIR data."
  exit 1
fi

# 下载 LU_TU 数据
echo "Downloading LU_TU data..."
$XIAN_HADOOP fs -get "$LU_TU_AFS_PATH" "$LU_TU_LOCAL"
if [ $? -ne 0 ]; then
  echo "Error: Failed to download LU_TU data."
  exit 1
fi

# 下载 MAPPING_FILE
echo "Downloading MAPPING_FILE..."
$XIAN_HADOOP fs -get "$MAPPING_FILE" "$MAPPING_LOCAL"
if [ $? -ne 0 ]; then
  echo "Error: Failed to download MAPPING_FILE."
  exit 1
fi

# 下载 tu_dsp_divide_factor
echo "Downloading tu_dsp_divide_factor..."
wget -d http://panama.baidu-int.com/panama/canal/transfer/bes2/4is5okq67acykasufj4qtfj3iep3dm1v/bizdict/tu_dsp_divide_factor -O "$DIVIDE_FACTOR_FILE"
if [ $? -ne 0 ]; then
  echo "Error: Failed to download tu_dsp_divide_factor.txt."
  exit 1
fi

# 合并 iaa.xx 文件并提取第二、三列的 deviced_id, userid
echo "Merging iaa.xx files and extracting userid..."
find "$BASE_LOCAL" -name "iaa.*" -exec awk '{print $2, $3, $4}' {} + > "$MERGED_IAA_FILE"
if [ ! -s "$MERGED_IAA_FILE" ]; then
  echo "Error: Merged userid file is empty."
  exit 1
fi
echo "Merged userid data saved to $MERGED_IAA_FILE"


# 合并 LU_TU 每小时数据
echo "Merging LU_TU hourly data..."
find "$LU_TU_LOCAL" -name "dsp_iaa_eshow_cpm.data" -exec cat {} + > "$MERGED_LU_TU_FILE"
if [ ! -s "$MERGED_LU_TU_FILE" ]; then
  echo "Error: Merged LU_TU file is empty."
  exit 1
fi
echo "Merged LU_TU hourly data into $MERGED_LU_TU_FILE"

# 运行 Python 脚本，传递合并后的文件
echo "Processing data with Python..."
python3 process_data.py "$MERGED_LU_TU_FILE" "$MAPPING_LOCAL" "$DIVIDE_FACTOR_FILE" "$MERGED_IAA_FILE" "./output/result" "$YESTERDAY"

if [ $? -eq 0 ]; then
  echo "Data processing completed successfully."
else
  echo "Error: Data processing failed."
  exit 1
fi

# 上传结果到 Palo
echo "Uploading final result to Palo..."
RESULT_FILE="./output/result_final_result_${YESTERDAY}.txt"
HOST="10.138.28.235"
USER="admin"
PASS="Bes_report"
DATABASE="bes_online_data"
TABLE="bes_iaa_roi_new"

function dump_palo() {
    echo "Uploading $RESULT_FILE to Palo table $TABLE..."

    ret=`curl --location-trusted -u ${USER}:${PASS} -T "$RESULT_FILE" -H "column_separator:\t" -H "max_filter_ratio:0.05" -H "timeout:1800" http://${HOST}:8030/api/${DATABASE}/${TABLE}/_stream_load`    

    echo "Palo API response: $ret"

    echo "$ret" | grep 'Success'
    if [[ $? -ne 0 ]]; then
        echo "Error: Failed to upload data to Palo."
        exit 1
    else
        echo "Data successfully uploaded to Palo table $TABLE."
    fi
}

dump_palo


