#include "bvar/bvar.h"
#include "feedas_bvar.h"

namespace feed {
namespace feedas {

bvar::LatencyRecorder g_nl_p0_res("nl_p0_res", "write");
bvar::LatencyRecorder g_nl_p1_res("nl_p1_res", "write");
bvar::LatencyRecorder g_nl_p2_res("nl_p2_res", "write");
bvar::LatencyRecorder g_nl_p3_res("nl_p3_res", "write");

bvar::LatencyRecorder g_nl_total_res("nl_total_res", "write");

bvar::LatencyRecorder g_nl_valid_pv("g_nl_valid_pv");

bvar::LatencyRecorder g_nl_invalid_pv("g_nl_invalid_pv");

bvar::LatencyRecorder g_nl_no_ad_pv("g_nl_no_ad_pv");

AsBVar AsBVar::_s_instance;

}
}
