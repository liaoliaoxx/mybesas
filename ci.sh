#!/bin/sh

function execshell()
{
    $@
    local ret=$?
    if [[ $ret -ne 0 ]]; then
        echo "$@ run fail"
        exit $ret
    fi
    return 0
}

function gen_conf_data_diff()
{
    if [[ ${AGILE_PIPELINE_NAME} = "ChangePipeline" ]]; then
        execshell sh -x gen_conf_data_diff.sh ${AGILE_MODULE_NAME} ${AGILE_BASE_REVISION} ${AGILE_COMPILE_BRANCH_REF}
    else
        execshell sh -x gen_conf_data_diff.sh ${AGILE_MODULE_NAME} ${AGILE_REVISION} ${AGILE_COMPILE_BRANCH}
    fi

    # list generated files 
    git status
    # ensure that the generated files exist in the output directory
    git add env/test/

    return 0
}

function bcloud_build()
{
    set -x
    gen_conf_data_diff
    bcloud build
}

function asanpft()
{
    set -x
    gen_conf_data_diff
    sh -x gen_BCLOUD.asan.sh && mv BCLOUD.asan BCLOUD && bcloud build
}

function cov_add_new()
{
    set -x
    gen_conf_data_diff
    covtool_proxy_biz -conf '{"CovType":"diff", "LocalCovData":true, "BcloudParam":"--targets=\"feedas\""}'
}

function cov_add_new_rb()
{
    set -x
    if [[ "x${is_green_channel}" = "x1" ]]; then
        mkdir -p ${BUILD_REPO_WS}/output
        touch ${BUILD_REPO_WS}/output/empty
        return 0
    fi
    gen_conf_data_diff
    covtool_proxy_biz -conf '{"CovType":"diff", "UserDiffData":true, "BaseRevision":"'${BASE_REVISION}'", "LocalCovData":true, "BcloudParam":"--targets=\"feedas\" --compiler=gcc12"}'
}

function cov_upload_new()
{
    set -x
    gen_conf_data_diff
    covtool_proxy_biz -conf '{"CovType":"req-all", "LocalCovData":true, "BcloudParam":"--targets=\"feedas\"","OnlyInstruFunc":true}'
}

function cov_add_new_all_bins()
{
    set -x
    gen_conf_data_diff
    covtool_proxy_biz -conf '{"CovType":"diff", "LocalCovData":true, "ExcludeDirs":["stub_tools"], "CovDataRecordMode":"a"}'
}
