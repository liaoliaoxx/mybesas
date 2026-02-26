#!/bin/sh

is_green_channel=$1
BASE_REVISION=$2

if [[ ${is_green_channel} == "0" ]]; then
    #echo "here"
    cov_for_agile -COV-TYPE add-diff -T feedas -PERFORMANCE -SEND_DIFF_BY_SELF -DIFF_COMMIT_ID ${BASE_REVISION}
else
    mkdir -p ${BUILD_REPO_WS}/output
    touch ${BUILD_REPO_WS}/output/empty
    exit 0
fi
