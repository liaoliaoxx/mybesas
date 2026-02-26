#include "pa_constants.h"
#include "store_gps_info.h"
#include "maps.h"
#include "feedas_utils.h"

namespace feed {
namespace feedas {

void GpsInfo::reset() {
    _mct_lng = 0.0;
    _mct_lat = 0.0;
    _radius = 0.0;
    _city_id = 0;
    _timestamp = 0;
}

bool GpsInfo::set_gps_info(const char *content) {
    if (load_data_from_content(content)) {
        CDEBUG_LOG("get gps_info[mct:(%lf,%lf),timestamp:%llu]",
                _mct_lng, _mct_lat, _timestamp);
        return true;
    }
    reset();
    CWARNING_LOG("load gps_info failed with content[%s]", content);
    return false;
}
bool GpsInfo::load_data_from_content(const char *content) {
    if (sscanf(content, "gps:%lf_%lf_%lf_%llu_%llu",
                &_mct_lng, &_mct_lat, &_radius, &_city_id, &_timestamp) != 5) {
        return false;
    }
    if (fabs(_mct_lng) < FLT_EPSILON && fabs(_mct_lat) < FLT_EPSILON) {
        return false;
    }
    return true;
}

bool GpsInfo::cal_distance_from_loc(double lng, double lat, double *dist) {
    bool is_valid_lng = lng >= DISTANCE_1METER || lng <= -DISTANCE_1METER;
    bool is_valid_lat = lat >= DISTANCE_1METER || lat <= -DISTANCE_1METER;
    if (_timestamp > 0 && (is_valid_lng || is_valid_lat)) {
        maps::dpoint_t user_loc(_mct_lng, _mct_lat);
        maps::dpoint_t store_loc(lng, lat);
        *dist = maps::utility::distance(maps::coor::mc2ll(user_loc),
                maps::coor::mc2ll(store_loc));
        CDEBUG_LOG("user_loc(%lf,%lf), store_loc(%lf,%lf), dist(%lf)",
                _mct_lng, _mct_lat, lng, lat, *dist);
        return true;
    }
    return false;
}

} // namespace feedas
} // namespace feed
