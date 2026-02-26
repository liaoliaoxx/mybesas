if [ ! -d "./hadoop-client-taihang" ];then
  wget data-im.baidu.com:/home/work/var/CI_DATA/im/static/hadoop_package/hadoop-client-taihang.tar.gz
  tar -xzvf hadoop-client-taihang.tar.gz   
fi
today=`date +"%Y%m%d"`
hour="0000"
result_cnt=2

source ~/.bashrc
INPUT_HDFS_PATH=hdfs://nmg01-taihang-hdfs.dmop.baidu.com:54310/app/dt/minos/1687/pblog/fengchao/simulation_pblog/5813/$today/$hour/*
echo $INPUT_HDFS_PATH
OUTPUT_HDFS_PATH=/app/ecom/native-ad/hewu/simulation/result
HADOOP_HOME=./hadoop-client-taihang/hadoop
$HADOOP_HOME/bin/hadoop fs -rmr $OUTPUT_HDFS_PATH
$HADOOP_HOME/bin/hadoop bistreaming \
    -input ${INPUT_HDFS_PATH} \
    -output ${OUTPUT_HDFS_PATH} \
    -inputformat org.apache.hadoop.mapred.SequenceFileAsBinaryInputFormat \
    -outputformat org.apache.hadoop.mapred.TextOutputFormat \
    -mapper simulator_mapper \
    -reducer simulator_mapper \
    -file simulator_mapper \
    -file simulator_mapper \
    -jobconf mapred.map.tasks=1000 \
    -jobconf mapred.job.name="hewu_feedas_simulator_bistreaming" \
    -jobconf mapred.job.queue.name="native-ad" \
    -jobconf mapred.job.priority=NORMAL \
    -jobconf mapred.max.map.failures.percent=10 \
    -jobconf mapred.job.reduce.capacity=1500 \
    -jobconf mapred.job.map.capacity=5000 \
    -jobconf stream.memory.limit=800 \
    -jobconf abaci.split.remote=true \
	-numReduceTasks 0

    
if [ ! -d "./result" ];then
  mkdir result
fi
cnt=0
for file in `$HADOOP_HOME/bin/hadoop fs -ls $OUTPUT_HDFS_PATH|grep -oP '/.*$'`
do
    echo $file
    $HADOOP_HOME/bin/hadoop fs -get $file ./result
    cnt=`expr $cnt + 1`
    if [ $cnt -eq $result_cnt ];then
        break
    fi
done
