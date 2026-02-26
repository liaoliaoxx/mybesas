#include <stdint.h>
#include <string>
#include <map>

namespace feed {
namespace feedas {

struct track_t {
    track_t ()
        : total_time(0),
        total_count(0),
        last_enter_time(0){};

    uint64_t total_time;
    uint64_t total_count;
    uint64_t last_enter_time;
};

typedef std::map<std::string, track_t> FuncTimeTrackerMap;

class FuncTimeTracker {
public:
    explicit FuncTimeTracker(bool is_open);
    virtual ~FuncTimeTracker();
    void init();
    void reset();
    void enter(std::string func_id);
    void leave(std::string func_id);
    bool is_in(std::string func_id) const;
    uint64_t count(std::string func_id) const;
    uint64_t elapse(std::string func_id) const;
private:
    track_t& track(std::string func_id);
    virtual uint64_t current_time() const;
    void reset_track_state(track_t& track) const;
    const track_t& track(std::string func_id) const;
    uint64_t elapse_time(uint64_t start, uint64_t end) const;
public:
    FuncTimeTrackerMap _track_map;
private:
    bool _is_open;
    track_t _empty;
};

class ScopedFuncTimeTracker {
public:
    ScopedFuncTimeTracker(FuncTimeTracker& timer, std::string func_id) :
        _p_timer(&timer),
        _func_id(func_id)
    {
        _p_timer->enter(_func_id);
    }
    ~ScopedFuncTimeTracker()
    {
        _p_timer->leave(_func_id);
    }
private:
    std::string _func_id;
    FuncTimeTracker* _p_timer;

};
    
#define BEGIN_FUNC_TIME_TRACKER(q_ctx, call_procedure) \
    do {\
        if (!g_switches_on(func_time_pblog_new)) {\
            break;\
        } \
        TD(q_ctx)._func_time_tracker.enter(call_procedure);\
    } while (0)

#define END_FUNC_TIME_TRACKER(q_ctx, call_procedure) \
    do {\
        if (!g_switches_on(func_time_pblog_new)) {\
            break;\
        } \
        TD(q_ctx)._func_time_tracker.leave(call_procedure);\
    } while (0)

} // namespace feedas
} // namespace feed
