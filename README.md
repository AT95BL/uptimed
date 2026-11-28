# uptimed

Uptime and SSL-certificate monitoring for small businesses, with incident explanations in plain language.

Most monitoring tools tell you *that* something broke, in terms only a sysadmin understands. uptimed
checks your websites and certificates, and when something fails it writes a short explanation for a
non-technical owner: what happened, what is known, what is only likely, and what to do next.

## How it works

```
┌──────────────────────┐  JSON events   ┌─────────────────────────┐
│ core (C++)           │ ─────────────► │ insight (Spring Boot)   │
│ HTTP + TLS checks    │  down /        │ stores incidents        │──► dashboard
│ state tracker        │  recovered     │ asks an LLM to explain  │    http://localhost:8080
└──────────────────────┘                └─────────────────────────┘
```

- **core** runs the checks on a schedule and prints an event only when a monitor changes state.
  A monitor is declared down after several consecutive failures, so one network blip does not raise an alert.
- **insight** receives those events, keeps an incident history, and asks Google Gemini to explain each
  new incident. If no key is configured or the model is unavailable, it falls back to template text,
  so every incident always has an explanation. Each one is labelled with where it came from.

The checks are deterministic. The LLM never decides whether something is down; it only explains.

## Quick start (Linux)

Requirements: g++ 13+, CMake 3.20+, libcurl and OpenSSL dev packages, JDK 17+, Maven.

```bash
sudo apt install -y build-essential cmake libcurl4-openssl-dev libssl-dev nlohmann-json3-dev maven openjdk-17-jdk
```

**1. Build the core**
```bash
cd core
cmake -B build -S . && cmake --build build -j$(nproc)
```

**2. Start the insight service**
```bash
export GEMINI_API_KEY=...        # optional; without it, template explanations are used
export GEMINI_MODELS="gemini-3.1-flash-lite,gemini-2.5-flash"   # optional, tried in order
cd insight
mvn spring-boot:run
```

**3. Connect them** (in a second terminal)
```bash
scripts/run.sh                   # uses core/config.json
```

Open http://localhost:8080 to see incidents and their explanations.

## Configuration

`core/config.json`:

| Field | Meaning |
|---|---|
| `interval_seconds` | Time between check rounds |
| `fail_threshold` | Consecutive failures before a monitor is declared down |
| `monitors[].type` | `http` or `tls` |
| `monitors[].target` | URL for `http`; `host` or `host:port` for `tls` |
| `monitors[].warn_days` | `tls` only: alert when the certificate expires in fewer days than this |
| `monitors[].timeout_ms` | Per-check timeout |

Run `uptimed -v` to also print every raw check result to stderr.

## Event format

See [docs/event-format.md](docs/event-format.md).

## Privacy and security

- When an incident opens, the monitor name, target URL and error text are sent to the configured LLM
  provider (Google Gemini). Page contents are never sent.
- The API key is read from the environment and is never written to a file or logged.
- The insight service listens on `127.0.0.1` only and has no authentication. Do not expose it publicly as is.

## Limitations and next steps

- The core's socket code is POSIX only (Linux, macOS).
- Only `http` and `tls` monitors exist; TCP and DNS checks are planned for layered diagnosis.
- No user accounts, alert delivery (email/Telegram) or multi-tenant support yet.
- Events are delivered by piping the core's output; native HTTP delivery from the core is planned.
