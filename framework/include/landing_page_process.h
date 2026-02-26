/***************************************************************************
 *
 * Copyright (c) 2016 Baidu.com, Inc. All Rights Reserved
 *
 **************************************************************************/



/**
 * @file landing_page_process.h
 * @author fansufei(com@baidu.com)
 * @date 2018/10/31
 * @brief
 *
 **/

#ifndef APP_ECOM_FEED_FEEDAS_FEEDAS_LANDING_PAGE_PROCESS_H
#define APP_ECOM_FEED_FEEDAS_FEEDAS_LANDING_PAGE_PROCESS_H

#include "feedas_adv_data.h"
#include "landingpage_info.pb.h"
#include "style_process.h"

namespace feed {
namespace feedas {

int add_params_to_landingpage_url(im::remix::QueryContext *q_ctx, advt_data_t* adv_data, char* url);
int add_bdvid_to_url(im::remix::QueryContext *q_ctx, advt_data_t* adv_data, char *url);
int add_bfid_to_url(im::remix::QueryContext *q_ctx, advt_data_t* adv_data, char *url);

int video_download_prepose(
        im::remix::QueryContext *q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data);

int video_max_image(
        im::remix::QueryContext *q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data);

int map2base64encode(std::map<std::string, std::string>& mapparams, std::string& jsres);

std::string to_params_string(std::map<std::string, std::string>& params);
std::string add_params_to_url(std::string url, std::map<std::string, std::string>& params);

} // namespace feedas
} // namespace feed
#endif
