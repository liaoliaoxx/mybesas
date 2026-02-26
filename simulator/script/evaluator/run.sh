#!/usr/bin/env bash


#DATE=2015111[0-9]
#DATE=20151111

hadoop=~/local/hadoop-client/hadoop/bin/hadoop
hadoop=/home/work/local/hadoop-client-model/hadoop/bin/hadoop
in_path=/app/ecom/fcr-model/wuyang/simulation/0704_prod/20170630/match_1_ctrthr_10000_output
in_path=/app/ecom/fcr-model/wuyang/simulation/0710_prod/20170709/cpm_100000_output
#in_path=/app/ecom/fcr-ad/wuyang/simulation/0704_prod/20170630/prod_output/part-*
#out_path=/app/ecom/fcr-ad/wuyang/simulation_eval/0704_prod/20170629/match_1_ctrthr_10000_output
#out_path=/app/ecom/fcr-ad/wuyang/simulation_eval/0704_prod/20170629/prod_output
#out_path=/app/ecom/fcr-model/wuyang/simulation_eval/0704_prod/20170629/match_1_ctrthr_15000_output
out_path=/app/ecom/fcr-model/wuyang/simulation_eval/0710_prod/20170709/cpm_100000_output

python_src=/share/python26.tar.gz#python26
python=python26/bin/python26.sh

job_name="simulation_eval"
map_capacity=1500
reduce_capacity=1
tasks=1


${hadoop} fs -rmr ${out_path}
${hadoop} streaming  \
    -D stream.num.map.output.key.fields=2 \
    -D num.key.fields.for.partition=1 \
    -partitioner org.apache.hadoop.mapred.lib.KeyFieldBasedPartitioner \
    -input ${in_path} \
    -output ${out_path} \
    -mapper "${python} simulation_evaluator_map.py" \
    -reducer "${python} simulation_evaluator_red.py" \
    -file simulation_evaluator_map.py \
    -file simulation_evaluator_red.py \
    -cacheArchive ${python_src} \
    -jobconf mapred.job.name=${job_name} \
    -jobconf mapred.job.map.capacity=${map_capacity} \
    -jobconf mapred.job.reduce.capacity=${reduce_capacity} \
    -jobconf mapred.reduce.tasks=${tasks} \
    -jobconf mapred.job.priority=VERY_HIGH
    #-outputformat org.apache.hadoop.mapred.lib.SuffixMultipleTextOutputFormat 
    #-jobconf mapred.output.compress=true \
    #-jobconf mapred.output.compression.codec=org.apache.hadoop.io.compress.GzipCodec
    #-jobconf stream.recordreader.compression=gzip

if [ $? != 0 ];then 
    echo "Failed....." && exit 1
fi

