#!/bin/sh

is_green_channel=$1
BASE_REVISION=$2

if [[ ${is_green_channel} == "0" ]]; then
    #echo "here"
    covtool_proxy_biz -conf '{"CovType":"diff", "UserDiffData":true, "BaseRevision":"'${BASE_REVISION}'", "LocalCovData":true, "BcloudParam":"--targets=\"feedas\" --compiler=gcc12"}'
else
    mkdir -p ${BUILD_REPO_WS}/output
    touch ${BUILD_REPO_WS}/output/empty
    exit 0
fi
