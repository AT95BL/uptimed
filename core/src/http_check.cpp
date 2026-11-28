#include "http_check.hpp"
#include <curl/curl.h>
#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>

static size_t discard(char*, size_t size, size_t nmemb, void*) { return size * nmemb; }

std::string utc_now_iso() {
    auto t = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
    std::tm tm{};
#ifdef _WIN32
    gmtime_s(&tm, &t);
#else
    gmtime_r(&t, &tm);
#endif
    std::ostringstream os;
    os << std::put_time(&tm, "%Y-%m-%dT%H:%M:%SZ");
    return os.str();
}

CheckResult run_http_check(const std::string& name, const std::string& url, long timeout_ms) {
    CheckResult r;
    r.monitor = name; r.type = "http"; r.target = url; r.timestamp = utc_now_iso();

    CURL* curl = curl_easy_init();
    if (!curl) { r.error = "curl init failed"; return r; }

    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_NOBODY, 1L);               // HEAD request
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT_MS, timeout_ms);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, discard);
    curl_easy_setopt(curl, CURLOPT_USERAGENT, "uptimed/0.1");

    CURLcode rc = curl_easy_perform(curl);
    if (rc == CURLE_OK) {
        curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &r.http_code);
        curl_off_t total_us = 0;
        curl_easy_getinfo(curl, CURLINFO_TOTAL_TIME_T, &total_us);
        r.latency_ms = static_cast<long>(total_us / 1000);
        r.ok = (r.http_code >= 200 && r.http_code < 400);
        if (!r.ok) r.error = "unexpected HTTP status " + std::to_string(r.http_code);
    } else {
        r.error = curl_easy_strerror(rc);   // e.g. "Couldn't resolve host name", "Timeout was reached"
    }
    curl_easy_cleanup(curl);
    return r;
}
