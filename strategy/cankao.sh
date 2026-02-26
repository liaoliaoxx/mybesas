#!/bin/bash
. /etc/profile
export LANG="en_US.UTF-8"

##################################### 自己配置 #####################################
module_name='bes_fc_ratio'
work_dir=$(cd "$(dirname "$0")";pwd)
home_work_dir=$(cd "$(dirname "$0")";cd ..;pwd)
echo -e "\n"
echo -e "$work_dir"
echo -e "$home_work_dir"

hour_dir=${work_dir}/data/hour_data

##################################### 导入配置 #####################################
#TIANQI_HADOOP='/home/work/wangyabin01/hadoop-client-for-work/hadoop-client-tianqi/hadoop/bin/hadoop'
TL_BIN="/home/disk1/mengyuwei/meng_program/hadoop-client/turing-client-lcx/hadoop/bin/hadoop"
XIAN_HADOOP='/home/disk1/mengyuwei/meng_program/hadoop-client/hadoop-client-xa/hadoop-client/hadoop/bin/hadoop'

#########例行数据地址
LOSS_DATA_PATH=afs://xiangshan.afs.baidu.com:9902/user/turinghtap/xserver/bes_fc_loss


########address推送地址
#ONLINE_PATH=userpath.bes_fc_ratio_dict
#EXP1_PATH=userpath.bes_fc_ratio_dict_exp1
#EXP2_PATH=userpath.bes_fc_ratio_dict_exp2
#EXP_PATH=userpath.bes_fc_ratio_dict_exp

#DIVISION_PATH=userpath.tu_userid_division_dict
ONLINE_PATH=afs://cnw-xa-main.afs.baidu.com:9902/user/native-bes-ad/dict_quick/appsid_crowd_dict
##################################### 时间配置  #####################################
if [ $# -eq 3 ];then
    DATE=$1
    HOUR=$2
    MIN=$3
else
    DATE=`date -d "0 days ago" +"%Y%m%d"`
    HOUR=`date -d "0 hour ago" +"%H"`
    MIN=`date -d "0 hour ago" +"%M"`
fi

COUNT=$[${MIN}/30]
DICT_MIN=$((${COUNT}*30))

if [ ${DICT_MIN} -eq 0 ]; then
    DICT_MIN=60
    HOUR=`date -d "${HOUR} 1 hour ago" +"%H"`
fi
if [ ${HOUR} -eq 23 ] && [ ${DICT_MIN} -eq 60 ]; then
    DATE=`date -d "${DATE} 1 days ago" +"%Y%m%d"`
fi

yesterday=`date -d "${DATE} 1 days ago" +"%Y%m%d"`
last_hour=`date -d "${HOUR} 1 hour ago" +"%H"`
day_before_yesterday=`date -d "${DATE} 2 days ago" +"%Y%m%d"`
data_before_30=`date -d "${DATE} 30 days ago" +"%Y%m%d"`
echo -e "current_date: $DATE"
data_before_3=`date -d "${DATE} 3 days ago" +"%Y%m%d"`


#######################################function 配置 ########################################
function Sleep_Wait_Path() {
    echo -e "\n-------------------- try test hadoop_path[$2]  --------------------"
    is_succ=0
    for ((i=1;i<=60;i++));
    do
        $1 fs -test -e $2
        if [ $? -ne 0 ];then
            echo -e "hadoop_path[$2] is not exist, sleep ....."
            sleep 1m
        else
            echo -e "\n-------------------- hadoop_path[$2] is exist !!! --------------------"
            is_succ=1
            break
        fi
    done
    if [ $is_succ -eq 0 ];then
        $1 fs -test -e $2
        echo -e "\nhadoop_path[$2] is not exist, break ....."
        exit -1
    fi
}

function check_file(){
    FILE_LN=$(cat $1|wc -l)
    if [ "${FILE_LN}" -eq "0" ]; then
        echo "error: $1 has 0 line!"
        exit -1
    else
        echo "check_file: $1 has ${FILE_LN} lines."
    fi
}

######################################### 更新逻辑  ############################################
MYSQL="/home/disk1/mengyuwei/.jumbo/bin/mysql"
user="admin"
pass="Bes_feedback"
database="bes_online_data"
host="100.66.48.195"
port="9030"

#load_pola_data(){
#    sql="SELECT date, cmatch, tu, userid, round((SUM(pay) + SUM(cpmpay) / 1000) / 100, 2) AS pay
#        FROM bes_online_data.bes_ocpc_feedback_mvp_new
#        WHERE cmatch IN (670, 671, 672, 700, 710, 973, 794)
#        AND date in (${yesterday}, ${DATE})
#        GROUP BY date, cmatch, tu, userid;"
#    ${MYSQL} -h${host} -P9030 -u${user} -p${pass} -D${database} -N -e "${sql}" > ${work_dir}/data/userid_tu_charge_data.txt_${yesterday}
#}

#load_pola_data


###### 小时级别扶持损失数据,迁移xdata数据流
Sleep_Wait_Path ${XIAN_HADOOP} ${LOSS_DATA_PATH}/${DATE}/${HOUR}/${DICT_MIN}/data/done
for ((iter=0; iter<=3; iter++)); do
    if [ ${HOUR} -eq '00' ]; then
        d_date=${DATE}
    else
        d_date=`date -d "${DATE} ${HOUR} $iter hour ago" +"%Y%m%d"`
    fi
    d_hour=`date -d "${DATE} ${HOUR} $iter hour ago" +"%H"`
    turing_data_path=${LOSS_DATA_PATH}/${d_date}/${d_hour}/${DICT_MIN}/data/bes_fc_loss.data
    local_data_path=${hour_dir}/${d_date}_${d_hour}_${DICT_MIN}
    if [ ! -f ${local_data_path} ]; then
        $XIAN_HADOOP fs -test -e $turing_data_path
        if [ $? -eq 0 ]; then
            $XIAN_HADOOP fs -get ${turing_data_path} ${local_data_path}
            check_file ${local_data_path}
            echo "[DEBUG] get ${local_data_path} done."
        else
            echo "[DEBUG] ${turing_data_path} do not exist."
        fi
    fi
done



############2. bidding 白名单
if [ -f ${work_dir}/data/hour_data/tu_white_list.txt ]; then
    rm ${work_dir}/data/hour_data/tu_white_list.txt*
    echo -e "rm history tu_white_list.txt"
fi
function get_bidding_tu_list() {
    try=1
    max_try=10
    while true
    do
        wget --tries=10 ftp://union:e66%23jar12DZ3@ftp.dcapp.baidu.com:/datainf/data/export/tu_white_list/tu_white_list.txt -O ${work_dir}/data/hour_data/tu_white_list_tmp.txt
        if [ $? -eq 0 ]; then
            row=`wc -l < ${work_dir}/data/hour_data/tu_white_list_tmp.txt`
            col=`awk -F'\t' '{print NF}' ${work_dir}/data/hour_data/tu_white_list_tmp.txt | sort -u | wc -l`
            echo "wget bidding tu zongkong dict row=$row col=$col"
            [ $row -ge 0 -a $col -le 1 ] && mv ${work_dir}/data/hour_data/tu_white_list_tmp.txt ${work_dir}/data/hour_data/tu_white_list.txt && return 0
        fi
        ((try++))
        [ $try -gt $max_try ] && echo "[ERROR] wget biding tu whitelist dict Failed, try more than $max_try times. return error." && return 1
        sleep 100s
    done
}
get_bidding_tu_list


#############3. bidding afd tac
if [ -f ${work_dir}/data/tac_data/divide_factor_afd ]; then
    rm ${work_dir}/data/tac_data/divide_factor_afd
    echo -e "rm history divide_factor_afd"
fi
wget http://panama.baidu-int.com/panama/canal/transfer/afd/ahk9of4owcx9c7q4/bizdict/divide_factor_afd -P ${work_dir}/data/tac_data
file_line=`cat ${work_dir}/data/tac_data/divide_factor_afd | wc -l`
file_day=`head -1 ${work_dir}/data/tac_data/divide_factor_afd | awk '{print $NF}'`
echo -e "file_line is $file_line and file_day is $file_day"
if [ $file_line -ne 0 ] && [ $file_day -eq ${DATE} ]; then
    cp ${work_dir}/data/tac_data/tu_tac.txt ${work_dir}/data/tac_data/data_bak/tu_tac.txt_${yesterday}
    rm ${work_dir}/data/tac_data/tu_tac.txt
    echo -e "rm history tu_tac.txt"
    cat ${work_dir}/data/tac_data/divide_factor_afd | awk '{print $3"\t"$1"\t"$2}' > ${work_dir}/data/tac_data/tu_tac.txt
fi


############ 4.company和app_sid获取

if [ -f ${work_dir}/data/company_data/buysell_tac_support_appsid_max_ratio_1.txt ]; then
    cp ${work_dir}/data/company_data/buysell_tac_support_day_limit_1.txt ${work_dir}/data/company_data/history/buysell_tac_support_day_limit_1.txt_${yesterday}
    rm ${work_dir}/data/company_data/buysell_tac_support_day_limit_1.txt
    echo -e "rm buysell_tac_support_day_limit_1"
fi
wget http://zongkong.baidu.com:/home/work/zongkong/userdata/28/buysell_tac_support_day_limit/buysell_tac_support_day_limit_1.txt -P ${work_dir}/data/company_data

if [ -f ${work_dir}/data/company_data/buysell_tac_support_appsid_max_ratio_1.txt ]; then
    cp ${work_dir}/data/company_data/buysell_tac_support_appsid_max_ratio_1.txt ${work_dir}/data/company_data/history/buysell_tac_support_appsid_max_ratio_1.txt_${yesterday}
    rm ${work_dir}/data/company_data/buysell_tac_support_appsid_max_ratio_1.txt
    echo -e "rm buysell_tac_support_appsid_max_ratio_1.txt"
fi
wget http://zongkong.baidu.com:/home/work/zongkong/userdata/30/buysell_tac_support_appsid_max_ratio/buysell_tac_support_appsid_max_ratio_1.txt  -P ${work_dir}/data/company_data


if [ -f $work_dir/data/exit_data/fc_support_label_exit.txt ]; then
    cp $work_dir/data/exit_data/fc_support_label_exit.txt $hour_dir/data/exit_data/fc_support_label_exit.txt_${DATE}_${last_hour}_${DICT_MIN}
fi

### 买变扶持tu
if [ -f $work_dir/data/hour_data/appsid_crowd_fc_dict.txt ]; then
    mv ${work_dir}/data/hour_data/appsid_crowd_fc_dict.txt ${work_dir}/data/hour_data/history/appsid_crowd_fc_dict.txt_${DATE}_${last_hour}_${DICT_MIN}
    echo -e "rm appsid_crowd_fc_dict"
fi
${XIAN_HADOOP} fs -get afs://cnw-xa-main.afs.baidu.com:9902/user/native-bes-ad/dict_quick/appsid_crowd_dict/appsid_crowd_fc_dict.txt  ${work_dir}/data/hour_data/appsid_crowd_fc_dict.txt

######### 计算实时分媒体的扶持损失
#script=$work_dir/script/xdata_do_strategy.py
script=$work_dir/script/label_exit_main.py
python $script ${DATE} ${HOUR} ${DICT_MIN}


#python3 ${work_dir}/check_feiliu.py ${ONLINE_PATH}/fc_support_label_exit.txt
#ret=`echo $?`
#if [[ $ret -eq 0 ]] || [[ $ret -eq 2 ]] || [[ $ret -eq 1 ]]; then
#    echo -e 'success check_feiliu'
#else
#    echo -e 'failed check_feiliu'
#    exit -1
#fi
########  推到线上
cd ${work_dir}/data/exit_data
rm fc_support_label_exit.txt.md5
md5sum fc_support_label_exit.txt > fc_support_label_exit.txt.md5


col=`awk -F'\t' '{print NF}' ${work_dir}/data/exit_data/fc_support_label_exit.txt |sort -u | wc -l`
row=`wc -l < ${work_dir}/data/exit_data/fc_support_label_exit.txt`
if [ $col -le 5 ]; then   
    if [ $row -ge 1000 ]; then
        ${XIAN_HADOOP} fs -test -e ${ONLINE_PATH}/fc_support_label_exit.txt
        if [ $? -eq 0 ];then
            ${XIAN_HADOOP} fs -rmr ${ONLINE_PATH}/fc_support_label_exit.txt
            ${XIAN_HADOOP} fs -rmr ${ONLINE_PATH}/fc_support_label_exit.txt.md5
            ${XIAN_HADOOP} fs -put ${work_dir}/data/exit_data/fc_support_label_exit.txt ${ONLINE_PATH}/
            ${XIAN_HADOOP} fs -put ${work_dir}/data/exit_data/fc_support_label_exit.txt.md5 ${ONLINE_PATH}/
            echo -e "put fc_support_label_exit.txt into hdfs path is_succ"
        fi
    fi
fi
cd ${work_dir}
###################### post process
################# 清理历史备份数据
#rm ${work_dir}/data/exit_data/fc_support_label_exit.txt_${data_before_30}*
rm ${work_dir}/data/tac_data/data_bak/tu_tac.txt_${data_before_3}
rm ${work_dir}/data/hour_data/${data_before_3}*
rm ${work_dir}/data/company_data/history/*${data_before_3}