#include <chrono>
#include <cstring>
#include <fstream>
#include <iostream>
#include <thread>
#include <curl/curl.h>
#include <nlohmann/json.hpp>
#include "http_check.hpp"
#include "tls_check.hpp"
#include "state_tracker.hpp"

using json = nlohmann::json;

// Usage: uptimed [config.json] [-v]
//   stdout: one JSON event per state change (down / recovered)   <- consumed by the insight service
//   stderr: with -v, every raw check result                      <- for debugging
int main(int argc, char** argv) {
    std::string path = "config.json";
    bool verbose = false;
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "-v") == 0) verbose = true;
        else path = argv[i];
    }

    std::ifstream in(path);
    if (!in) { std::cerr << "Cannot open config: " << path << "\n"; return 1; }
    json cfg = json::parse(in, nullptr, /*allow_exceptions=*/false);
    if (cfg.is_discarded()) { std::cerr << "Invalid JSON in " << path << "\n"; return 1; }

    const int interval = cfg.value("interval_seconds", 30);
    StateTracker tracker(cfg.value("fail_threshold", 2));
    curl_global_init(CURL_GLOBAL_DEFAULT);

    while (true) {
        for (const auto& m : cfg["monitors"]) {
            const std::string type = m.value("type", "");
            const long timeout = m.value("timeout_ms", 5000);
            CheckResult res;
            if (type == "http")     res = run_http_check(m["name"], m["target"], timeout);
            else if (type == "tls") res = run_tls_check(m["name"], m["target"], m.value("warn_days", 14), timeout);
            else continue;   // tcp / dns come next

            if (verbose) std::cerr << res.to_json().dump() << std::endl;
            if (auto event = tracker.update(res)) std::cout << event->dump() << std::endl;
        }
        std::this_thread::sleep_for(std::chrono::seconds(interval));
    }
}
