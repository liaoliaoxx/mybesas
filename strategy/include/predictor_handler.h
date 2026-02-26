#ifndef BAIDU_NATIVE_ADS_FEEDAS_STRATEGY_INCLUDE_DATA_PREPARE_H
#define BAIDU_NATIVE_ADS_FEEDAS_STRATEGY_INCLUDE_DATA_PREPARE_H 

#include "predictor_api.pb.h"
#include "feedas_adv_data.h"
#include "ctrx_weight_item.pb.h"
#include "remix_pub.h"

namespace feed {
namespace feedas {

namespace predict {

int besroihq_handler(
        im::remix::QueryContext*, const feed::predictor::api::ResQuality&, feed::feedas::advt_data_t*);
int besroiq_handler(
        im::remix::QueryContext*, const feed::predictor::api::ResQuality&, feed::feedas::advt_data_t*);
int feedbesroihq_coldboost_handler(
        im::remix::QueryContext*, const feed::predictor::api::ResQuality&, feed::feedas::advt_data_t*);
int feeddnnbesq_handler(
        im::remix::QueryContext*, const feed::predictor::api::ResQuality&, feed::feedas::advt_data_t*);
int feedwconvq_handler(
        im::remix::QueryContext*, const feed::predictor::api::ResQuality&, feed::feedas::advt_data_t*);
int bes_deeproiq_handler(
        im::remix::QueryContext*, const feed::predictor::api::ResQuality&, feed::feedas::advt_data_t*);
int bes_remain_deeproiq_handler(
        im::remix::QueryContext*, const feed::predictor::api::ResQuality&, feed::feedas::advt_data_t*);
int bes_winq_handler(
        im::remix::QueryContext*, const feed::predictor::api::ResQuality&, feed::feedas::advt_data_t*);
int bes_winq_new_handler(
        im::remix::QueryContext*, const feed::predictor::api::ResQuality&, feed::feedas::advt_data_t*);
int bes_remarketq_handler(
        im::remix::QueryContext*, const feed::predictor::api::ResQuality&, feed::feedas::advt_data_t*);
int feedpayq_handler(
        im::remix::QueryContext*, const feed::predictor::api::ResQuality&, feed::feedas::advt_data_t*);

} // namespace predict
} // namespace feedas
} // namespace feed

#endif // BAIDU_NATIVE_ADS_FEEDAS_STRATEGY_INCLUDE_DATA_PREPARE_H
