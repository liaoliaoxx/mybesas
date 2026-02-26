#pragma once

#include <stdint.h>

namespace feed {
namespace feedas {

class GpsInfo {
public:
    GpsInfo() {
        reset();
    }
    void reset();
    bool set_gps_info(const char *content);

public:
    bool cal_distance_from_loc(double lng, double lat, double *dist);

private:
    double _mct_lng, _mct_lat;
    double _radius;
    uint64_t _city_id;
    // 内部用以判断数据有效性
    uint64_t _timestamp;

    bool load_data_from_content(const char *content);
};

} // namespace mixer
} // namespace store

