#include "tls_check.hpp"
#include "http_check.hpp"   // utc_now_iso()

#include <openssl/ssl.h>
#include <openssl/err.h>
#include <openssl/x509.h>
#include <netdb.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>

#include <chrono>
#include <ctime>
#include <memory>

namespace {

struct Endpoint { std::string host; std::string port = "443"; };

Endpoint parse_target(const std::string& t) {
    Endpoint e;
    auto pos = t.rfind(':');
    if (pos == std::string::npos) { e.host = t; }
    else { e.host = t.substr(0, pos); e.port = t.substr(pos + 1); }
    return e;
}

int connect_tcp(const Endpoint& e, long timeout_ms, std::string& err) {
    addrinfo hints{}, *res = nullptr;
    hints.ai_socktype = SOCK_STREAM;
    int rc = getaddrinfo(e.host.c_str(), e.port.c_str(), &hints, &res);
    if (rc != 0) { err = std::string("DNS lookup failed: ") + gai_strerror(rc); return -1; }

    int fd = -1;
    for (addrinfo* p = res; p; p = p->ai_next) {
        fd = socket(p->ai_family, p->ai_socktype, p->ai_protocol);
        if (fd < 0) continue;
        timeval tv{ timeout_ms / 1000, (timeout_ms % 1000) * 1000 };
        setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);
        setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof tv);   // also bounds connect() on Linux
        if (connect(fd, p->ai_addr, p->ai_addrlen) == 0) break;
        close(fd); fd = -1;
    }
    freeaddrinfo(res);
    if (fd < 0) err = "TCP connection failed or timed out";
    return fd;
}

std::string asn1_to_iso(const ASN1_TIME* t) {
    // Convert via difference from epoch.
    ASN1_TIME* epoch = ASN1_TIME_set(nullptr, 0);
    int days = 0, secs = 0;
    ASN1_TIME_diff(&days, &secs, epoch, t);
    ASN1_STRING_free(epoch);
    std::time_t ts = static_cast<std::time_t>(days) * 86400 + secs;
    std::tm tm{};
    gmtime_r(&ts, &tm);
    char buf[32];
    std::strftime(buf, sizeof buf, "%Y-%m-%dT%H:%M:%SZ", &tm);
    return buf;
}

} // namespace

CheckResult run_tls_check(const std::string& name, const std::string& target,
                          int warn_days, long timeout_ms) {
    CheckResult r;
    r.monitor = name; r.type = "tls"; r.target = target; r.timestamp = utc_now_iso();
    auto start = std::chrono::steady_clock::now();

    Endpoint e = parse_target(target);
    int fd = connect_tcp(e, timeout_ms, r.error);
    if (fd < 0) return r;

    std::unique_ptr<SSL_CTX, decltype(&SSL_CTX_free)> ctx(SSL_CTX_new(TLS_client_method()), SSL_CTX_free);
    // We want to READ the certificate even if it is expired or untrusted, so don't abort the handshake.
    SSL_CTX_set_verify(ctx.get(), SSL_VERIFY_NONE, nullptr);

    std::unique_ptr<SSL, decltype(&SSL_free)> ssl(SSL_new(ctx.get()), SSL_free);
    SSL_set_fd(ssl.get(), fd);
    SSL_set_tlsext_host_name(ssl.get(), e.host.c_str());   // SNI

    if (SSL_connect(ssl.get()) != 1) {
        unsigned long code = ERR_get_error();
        char buf[256]; ERR_error_string_n(code, buf, sizeof buf);
        r.error = std::string("TLS handshake failed: ") + buf;
        close(fd);
        return r;
    }

    std::unique_ptr<X509, decltype(&X509_free)> cert(SSL_get1_peer_certificate(ssl.get()), X509_free);
    if (!cert) { r.error = "server presented no certificate"; close(fd); return r; }

    const ASN1_TIME* not_after = X509_get0_notAfter(cert.get());
    int days = 0, secs = 0;
    ASN1_TIME* now = ASN1_TIME_set(nullptr, std::time(nullptr));
    ASN1_TIME_diff(&days, &secs, now, not_after);   // negative if already expired
    ASN1_STRING_free(now);

    r.days_remaining = days;
    r.expires_at = asn1_to_iso(not_after);
    r.latency_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                       std::chrono::steady_clock::now() - start).count();

    if (days < 0)               r.error = "certificate expired " + std::to_string(-days) + " day(s) ago";
    else if (days < warn_days)  r.error = "certificate expires in " + std::to_string(days) + " day(s)";
    r.ok = r.error.empty();

    SSL_shutdown(ssl.get());
    close(fd);
    return r;
}
