# Event format

`uptimed` writes one JSON object per line (NDJSON) to stdout. Only state changes are emitted.
The insight service accepts the same objects at `POST /api/events`.

## `down`

Emitted once, after `fail_threshold` consecutive failed checks.

```json
{
  "event": "down",
  "monitor": "Expired cert test",
  "type": "tls",
  "target": "expired.badssl.com:443",
  "timestamp": "2026-11-28T20:30:00Z",
  "consecutive_failures": 2,
  "check": {
    "monitor": "Expired cert test",
    "type": "tls",
    "target": "expired.badssl.com:443",
    "ok": false,
    "latency_ms": 112,
    "error": "certificate expired 4247 day(s) ago",
    "timestamp": "2026-11-28T20:30:00Z",
    "days_remaining": -4247,
    "expires_at": "2015-04-12T23:59:59Z"
  }
}
```

## `recovered`

Emitted on the first successful check after a `down`. `down_since` is the time the monitor
was declared down.

```json
{
  "event": "recovered",
  "monitor": "Expired cert test",
  "type": "tls",
  "target": "expired.badssl.com:443",
  "timestamp": "2026-11-28T21:00:00Z",
  "consecutive_failures": 0,
  "down_since": "2026-11-28T20:30:00Z",
  "check": { "ok": true }
}
```

## The `check` object

| Field | Types | Meaning |
|---|---|---|
| `ok` | all | Result of this check |
| `error` | all | Empty when `ok`; otherwise the reason |
| `latency_ms` | all | Duration of the check |
| `http_code` | `http` | Status code; `0` if no response was received |
| `days_remaining`, `expires_at` | `tls` | Days until the certificate expires (negative if expired) |

## Insight service API

- `POST /api/events`: accepts a `down` or `recovered` event, returns the incident. A repeated `down`
  for an incident that is already open changes nothing.
- `GET /api/incidents`: all incidents, newest first, each with `status`, `explanation` and `explanationSource`.
