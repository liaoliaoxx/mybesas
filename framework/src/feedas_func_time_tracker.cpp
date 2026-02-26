#include <sys/time.h>
#include <cstddef>
#include "feedas_func_time_tracker.h"

namespace feed {
namespace feedas {

FuncTimeTracker::FuncTimeTracker(bool is_open) {
    init();
    _is_open = is_open;

}

FuncTimeTracker::~FuncTimeTracker() {
    // do nothing.
}

void FuncTimeTracker::init() {
    reset();
    reset_track_state(_empty);
}

void FuncTimeTracker::reset() {
    _track_map.clear();
}

void FuncTimeTracker::enter(std::string func_id) {
    if (is_in(func_id)) {
        return;
    }
    track_t& st = track(func_id);
    uint64_t curr_time = current_time();
    st.last_enter_time = curr_time;
    ++st.total_count;
}

void FuncTimeTracker::leave(std::string func_id) {

    if (!is_in(func_id)) {
        return;
    }
    track_t& st = track(func_id);
    uint64_t curr_time = current_time();
    st.total_time += elapse_time(st.last_enter_time, curr_time);
    st.last_enter_time = 0;
}

uint64_t FuncTimeTracker::elapse(std::string func_id) const {
    const track_t& st = track(func_id);
    return st.total_time;
}

uint64_t FuncTimeTracker::count(std::string func_id) const {
    const track_t& st = track(func_id);
    return st.total_count;
}

bool FuncTimeTracker::is_in(std::string func_id) const {
    FuncTimeTrackerMap::const_iterator it = _track_map.find(func_id);
    if (it != _track_map.end()) {
        return (it->second.last_enter_time != 0);
    }
    return false;
}

void FuncTimeTracker::reset_track_state(track_t& st) const {
    st.last_enter_time = 0;
    st.total_time = 0;
    st.total_count = 0;
}

const track_t& FuncTimeTracker::track(std::string func_id) const {
    return const_cast<FuncTimeTracker*>(this)->track(func_id);
}

track_t& FuncTimeTracker::track(std::string func_id) {
    FuncTimeTrackerMap::iterator it = _track_map.find(func_id);
    if (it != _track_map.end()) {
        return it->second;
    }
    std::pair<FuncTimeTrackerMap::iterator, bool> ret = \
        _track_map.insert(std::pair<std::string, track_t>(func_id, track_t()));

    if (ret.second) {
        return (ret.first)->second;
    }
    return _empty;
}

uint64_t FuncTimeTracker::current_time() const {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return tv.tv_sec * 1000000UL + tv.tv_usec;
}

uint64_t FuncTimeTracker::elapse_time(uint64_t start, uint64_t end) const {
    if (start >= end) {
        return 0;
    }
    return (end - start);
}

}
}
/* vim: set ts=4 sw=4 sts=4 tw=100 */
