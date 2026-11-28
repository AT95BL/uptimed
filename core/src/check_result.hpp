#pragma once
#include <string>
#include <nlohmann/json.hpp>

struct CheckResult {
    std::string monitor;
    std::string type;        // "http" | "tls" (later: "tcp", "dns")
    std::string target;
    bool ok = false;
    long http_code = 0;      // http only
    long latency_ms = 0;
    long days_remaining = 0; // tls only
    std::string expires_at;  // tls only, ISO 8601 UTC
    std::string error;       // empty when ok
    std::string timestamp;   // ISO 8601, UTC

    nlohmann::json to_json() const {
        nlohmann::json j = {
            {"monitor", monitor}, {"type", type}, {"target", target},
            {"ok", ok}, {"latency_ms", latency_ms},
            {"error", error}, {"timestamp", timestamp}
        };
        if (type == "http") j["http_code"] = http_code;
        if (type == "tls") { j["days_remaining"] = days_remaining; j["expires_at"] = expires_at; }
        return j;
    }
};
