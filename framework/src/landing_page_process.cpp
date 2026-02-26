/***************************************************************************
 *
 * Copyright (c) 2018 Baidu.com, Inc. All Rights Reserved
 *
 **************************************************************************/
 
 
 
/**
 * @file landing_page_process.cpp
 * @author fansufei(com@baidu.com)
 * @date 2018/10/31
 * @brief
 *
 **/

#include "landing_page_process.h"
#include <math.h>
#include <xbuiltin/DictV2.h>
#include <string>
#include <vector>
#include <boost/algorithm/string/join.hpp>
#include <boost/archive/iterators/base64_from_binary.hpp>
#include <boost/archive/iterators/binary_from_base64.hpp>
#include <boost/archive/iterators/transform_width.hpp>
#include <string>
#include <iostream>
#include <sstream>
#include <map>
#include <boost/property_tree/ptree.hpp>
#include <boost/property_tree/json_parser.hpp>
#include "feedas_utils.h"
#include "feedas_dict.h"
#include "feedas_gflags.h"
#include "feedas_defines.h"
#include "data_manager_module.h"
#include "req_process_module.h"
#include "feedas_rcv_url.h"
#include "ul_sign.h"
#include "sshell.h"
#include "libsfenc.h"
#include "el_string.h"
#include <base/base64.h>
#include "enc_util/karea_util.h"
#include "bsl/var/GbkJsonDeserializer.h"

using boost::property_tree::ptree;
using boost::property_tree::read_json;
using boost::property_tree::write_json;

namespace feed {
namespace feedas {

static const char* MARKETING_LP_FLAG1 = "isite.baidu.com";
static const char* MARKETING_LP_FLAG2 = "sjh.baidu.com";

using im::remix::QueryContext;

int add_params_to_landingpage_url(
        im::remix::QueryContext *q_ctx,
        advt_data_t* adv_data, char *url) {
    CHECK_WARNING_RETURN(q_ctx);
    CHECK_WARNING_RETURN(adv_data);
    std::string yidongyingxiaoye_urls = PD()->global_params_conf->yidongyingxiaoye_urls();
    if (!is_contain_config_strings(std::string(url), yidongyingxiaoye_urls, ',')) {
        CDEBUG_LOG("not yidongyingxiaoye url");
        return 0;
    }
    add_bdvid_to_url(q_ctx, adv_data, url);
    if(g_switches_on(add_bfid_to_video_target_rcv_url)){
        add_bfid_to_url(q_ctx, adv_data, url);
    }
    return 0;

}

int add_bdvid_to_url(
        im::remix::QueryContext *q_ctx,
        advt_data_t* adv_data, char *url) {
    CHECK_WARNING_RETURN(q_ctx != NULL && adv_data != NULL && url != NULL);
    
    bsl::string bdvid_buf;
    bdvid_buf.clear();
    bdvid_buf.appendf("%lu_%d_%d", 
            TD(q_ctx).aspreq_data.qid_64, adv_data->cmatch, adv_data->rank);
    CDEBUG_LOG("pack bdvid_buf [%s]", bdvid_buf.c_str());
    char enc_buf[bdvid_buf.length() * 4 / 3 + 2];
    uint32_t enc_buf_len = sizeof(enc_buf);
    bool ret = anti::enc::KAreaUtil::encode_base64((const char*)bdvid_buf.c_str(), bdvid_buf.size(),
            enc_buf, &enc_buf_len);
    if (ret != true) {
        CWARNING_LOG("pack bdvid_buf bc_base64_enc failed, ret[%d]", ret);
        return -1;
    } else {
        bsl::string tmp_url = bsl::string(url);
        bsl::string param;
        param.appendf("fid=%s", enc_buf);
        param.appendf("&ch=3");
        CDEBUG_LOG("cip url add ch=3");
        add_params_to_url(tmp_url, param.c_str());
        snprintf(url, MAX_ADV_URL_LEN, "%s", tmp_url.c_str());
    }

    return 0;
}

int add_bfid_to_url(
        im::remix::QueryContext *q_ctx,
        advt_data_t* adv_data, char *url) {
    CHECK_WARNING_RETURN(q_ctx != NULL && adv_data != NULL && url != NULL);
    
    CDEBUG_LOG("execute add add_bfid_to_url process");
    std::string bfid_params = "bfid=" + generate_bfid(q_ctx, *adv_data); 
    std::string tmp_url = std::string(url);
    add_params_to_url(tmp_url, bfid_params);
    snprintf(url, MAX_ADV_URL_LEN, "%s", tmp_url.c_str());
    CDEBUG_LOG("after add bfid, url is [%s]", url);

    return 0;
}


char VIDEO_DOWNLOAD_PREPOSE_INFOS_DICT[] = "video_download_prepose_info";
int video_download_prepose(
        im::remix::QueryContext *q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data) {
    CHECK_WARNING_RETURN(q_ctx != NULL && p_resource_pool != NULL);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    uint32_t os_type = td.aspreq_data.os_id;
    if (os_type != MOB_OS_ID_ANDROID) {
        CDEBUG_LOG("the os type is[%u] not hit", os_type);
        return 0;
    }
    uint32_t mt_id = adv_data.mt_id;
    std::string video_download_prepose_mtids = PD()->global_params_conf->video_download_prepose_mtids();
    if (mt_id <= 0 || ! is_mt_in_config(video_download_prepose_mtids,mt_id)) {
        CDEBUG_LOG("the mt id is[%u] not hit", adv_data.mt_id);
        return 0;
    }
    int flag = 0;
    std::string video_download_prepose_srcids = PD()->global_params_conf->video_download_prepose_srcids();
    for (int src_idx = 0; src_idx < aspreq_data.src_num; ++src_idx) {
        int src_id = aspreq_data.src_id[src_idx];
        if (is_src_in_config(video_download_prepose_srcids, src_id)) {    
            flag = 1;
            break;
        } else {
            CDEBUG_LOG("the src id is[%d] not hit", src_id);
            continue;   
        }
    }
    if (flag == 0) {
        return 0;
    }
    const feed::feedas::new_dict::z::VideoDownloadPreposeInfo::V* video_download_prepose_res_ptr = NULL;
    if ((video_download_prepose_res_ptr = VideoDownloadPreposeInfo::seek(adv_data.idea_id)) != NULL) {
        CDEBUG_LOG("video download prepose execute");
        try {
            json_dict["download_url"] = p_resource_pool->create<bsl::var::String>(video_download_prepose_res_ptr->download_url().c_str());
            json_dict["apk_name"] = p_resource_pool->create<bsl::var::String>(video_download_prepose_res_ptr->apk_name().c_str());
            CDEBUG_LOG("video_download_prepose_dict idea_id[%lu],mt_id=[%u],download_url[%s],apk_name[%s]",
                        adv_data.idea_id, adv_data.mt_id,json_dict["download_url"].c_str(), json_dict["apk_name"].c_str());
        
        } catch (...) {
            CWARNING_LOG("change json dict  add download prepose info failed");
            return -1;
        }
    } else {
        CDEBUG_LOG("video_download_prepose idea_id[%lu] not hit", adv_data.idea_id);
    }
    return 0;
}


char VIDEO_MAX_IMAGE_DICT[] = "video_max_image_dict";
int video_max_image(
        im::remix::QueryContext *q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data) {
    CHECK_WARNING_RETURN(q_ctx != NULL && p_resource_pool != NULL);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
 
    std::string video_max_image_srcids = PD()->global_params_conf->video_max_image_srcids();
    std::string video_max_image_mtids = PD()->global_params_conf->video_max_image_mtids();
 
    int src_id = adv_data.src_id;
    if (!is_src_in_config(video_max_image_srcids, src_id)){
        CDEBUG_LOG("src_id[%u] not hit", src_id);
        return 0;
    }
    
    uint32_t mt_id = adv_data.mt_id;
    if (mt_id <= 0 || ! is_src_in_config(video_max_image_mtids, mt_id)) {
        CDEBUG_LOG("the mt id is[%u] not hit", adv_data.mt_id);
        return 0;
    }

    CDEBUG_LOG("video_max_image execute");
    const feed::feedas::new_dict::z::VideoMaxImageDict::V* video_max_image_res_ptr = NULL;
    if ((video_max_image_res_ptr = VideoMaxImageDict::seek(adv_data.idea_id)) == NULL) {
        CDEBUG_LOG("video_max_image_dict idea_id[%lu] not hit", adv_data.idea_id);
        return 0;
    }

    try {
        json_dict["video_background_image"] = p_resource_pool->create<bsl::var::String>(
            video_max_image_res_ptr->background_image().c_str());

        CDEBUG_LOG(
            "video_max_image_dict idea_id[%lu],background_image[%s]", 
            adv_data.idea_id, 
            json_dict["video_background_image"].c_str());
    } catch (...) {
        CWARNING_LOG("change josn_dict video max image failed");
        return -1;
    }

    return 0;
}

int map2base64encode(std::map<std::string, std::string>& mapparams, std::string& jsres) {
    try{
        const char * jsonstr = "{'i':{'ideaid':'','cuid':'','userid':''},'e':{'pw':'', 'pid':'3', 'expid':''}}";
        bsl::ResourcePool rp;
        bsl::var::GBKJsonDeserializer jd(rp);
        bsl::var::IVar& query = jd.deserialize(jsonstr);
        query["i"]["ideaid"] = mapparams["idea_id"].c_str();
        query["i"]["userid"] = mapparams["user_id"].c_str();
        query["i"]["cuid"] = mapparams["cuid"].c_str();
        query["e"]["pw"] = mapparams["pw"].c_str();
        query["e"]["expid"] = mapparams["expid"].c_str();

        bsl::var::JsonSerializer js;
        bsl::AutoBuffer buf;
        js.set_input_encoding(bsl::var::JsonSerializer::GBK);
        js.serialize(query, buf);

        const std::string& user_info = std::string(buf.c_str());
        base::Base64Encode(user_info, &jsres);

    }catch (const bsl::Exception &cre) {
        CWARNING_LOG("bsl except msg:%s", cre.what());
        CWARNING_LOG("bsl except stack:%s", cre.stack());
        return -1;
    } catch (const std::exception &cre) {
        CWARNING_LOG("std except msg:%s", cre.what());
        return -1;
    } catch (...) {
        CWARNING_LOG("other except");
        return -1;
    }
    return 0;
}

std::string to_params_string(std::map<std::string, std::string>& params)
{
    if (params.empty()) {
       return "";
    }
    std::string data="";
    std::vector<std::string> list;
    for (std::map<std::string, std::string>::iterator iter = params.begin();
        iter != params.end(); iter++) {
        list.push_back(iter->first + "=" + iter->second);
    }
    data = boost::algorithm::join(list, "&");
    return data;
}

std::string add_params_to_url(std::string url, std::map<std::string, std::string>& params)
{
    if (params.empty()) {
       return url;
    }
    std::string querystring = to_params_string(params);
    if (querystring.empty()) {
        return url;
    }
    if (url.find('?') == std::string::npos) {
        url = url + "?" + querystring;
    } else {
        url = url + "&" + querystring;
    }
    return url;
}

} // namespace feedas
} // namespace feed
