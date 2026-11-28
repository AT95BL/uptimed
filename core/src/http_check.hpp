#pragma once
#include "check_result.hpp"

CheckResult run_http_check(const std::string& name, const std::string& url, long timeout_ms);
std::string utc_now_iso();
