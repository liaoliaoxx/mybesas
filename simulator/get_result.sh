source ./taihang.sh

rm -rf .result
OUTPUT_PATH=./.result
HDFS_PATH=`grep "^OUTPUT_HDFS_PATH" autogen.sh | awk -F"=" '{print $2}' | tr -s '\n'`
echo "HDFS实验结果路径：$HDFS_PATH"

#解析结果文件路径
tmp_result_dir_file=".tmp_result_dir_file_$$"
hadoop fs -ls $HDFS_PATH | grep '/' | awk -F" " '{print $NF}' > $tmp_result_dir_file
[[ $? -ne 0 ]] && {
    echo "获取HDFS实验输出路径下的目录失败!"
    exit 1
}

#读取结果文件内容
cat $tmp_result_dir_file | while read line;
do
    exp_name=`echo $line | awk -F"/" '{print $NF}'`
    result_file="$line/*"
    mkdir -p $OUTPUT_PATH/$exp_name
    echo "从HDFS中读取实验结果数据，HDFS路径$result_file，本地保存路径$OUTPUT_PATH/$exp_name/"
    hadoop fs -get $result_file "$OUTPUT_PATH/$exp_name/"
    [[ $? -ne 0 ]] && {
        echo "获取实验结果数据失败!"
        exit 1
    }
done

#筛选出结果文件内容
tmp_result_file=".tmp_result_file_$$"

cat $tmp_result_dir_file | while read line;
do
    exp_name=`echo $line | awk -F"/" '{print $NF}'`
    #cat $OUTPUT_PATH/$exp_name.txt | grep -v '^$' | awk -F"\t" -v exp_name="$exp_name" '{print $0 "\t" exp_name}' >> $tmp_result_file
    cat $OUTPUT_PATH/$exp_name/* | grep -v '^$' | awk -F"\t" -v exp_name="$exp_name" '{print $0 exp_name}' >> $tmp_result_file
done

final_result_file="result.txt"
cat $tmp_result_file | python ./script/huizong.py > $final_result_file
cat $final_result_file

rm -f $tmp_result_dir_file
rm -f $tmp_result_file
exit 0
