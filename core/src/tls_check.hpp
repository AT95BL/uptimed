#pragma once
#include "check_result.hpp"

// target is "host" or "host:port" (default port 443).
// Reports ok=false if the certificate expires in fewer than warn_days days (or is already expired).
CheckResult run_tls_check(const std::string& name, const std::string& target,
                          int warn_days, long timeout_ms);
