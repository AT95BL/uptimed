#pragma once
#include <map>
#include <optional>
#include <string>
#include <nlohmann/json.hpp>
#include "check_result.hpp"

// Turns a stream of raw check results into a stream of state-change events.
// A monitor is declared DOWN only after `fail_threshold` consecutive failed checks
// (avoids alert spam from a single network blip) and RECOVERED on the first success after that.
class StateTracker {
public:
    explicit StateTracker(int fail_threshold = 2) : threshold_(fail_threshold < 1 ? 1 : fail_threshold) {}

    // Returns an event when the monitor's state changed, otherwise std::nullopt.
    std::optional<nlohmann::json> update(const CheckResult& r) {
        MonitorState& st = states_[r.monitor + "|" + r.type];

        if (r.ok) {
            st.consecutive_failures = 0;
            if (st.state == State::Up) return std::nullopt;
            const bool was_down = (st.state == State::Down);
            const std::string down_since = st.since;
            st.state = State::Up;
            st.since = r.timestamp;
            if (!was_down) return std::nullopt;      // first-ever success: nothing to report
            return make_event("recovered", r, st, down_since);
        }

        ++st.consecutive_failures;
        if (st.state == State::Down || st.consecutive_failures < threshold_) return std::nullopt;
        st.state = State::Down;
        st.since = r.timestamp;
        return make_event("down", r, st, "");
    }

private:
    enum class State { Unknown, Up, Down };
    struct MonitorState {
        State state = State::Unknown;
        int consecutive_failures = 0;
        std::string since;   // timestamp of the last state change
    };

    static nlohmann::json make_event(const char* kind, const CheckResult& r,
                                     const MonitorState& st, const std::string& down_since) {
        nlohmann::json e = {
            {"event", kind},
            {"monitor", r.monitor}, {"type", r.type}, {"target", r.target},
            {"timestamp", r.timestamp},
            {"consecutive_failures", st.consecutive_failures},
            {"check", r.to_json()}      // the raw result that triggered the change
        };
        if (!down_since.empty()) e["down_since"] = down_since;
        return e;
    }

    int threshold_;
    std::map<std::string, MonitorState> states_;
};
