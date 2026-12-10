# Security

Each problem found in Phponly is closed by a design rule and covered by a test.

| Phponly problem | cpponly rule | Test |
| --- | --- | --- |
| Missing `QUERY_STRING` TypeError | Query is an optional map; absent is empty | `RequestTest` |
| Routes matched path plus query | Router sees the decoded path only | `AppTest` |
| 404 sent as 200 | Real 404, and 405 with `Allow` | `AppTest` |
| Relative view path | View root is absolute from config | `ViewTest` |
| Shell injection in `only` | `posix_spawnp` with argv, validated names | `CliTest` |
| Unpinned packages | vcpkg baseline pinned; inja fetched at a fixed commit | Manifest |
| No output escaping | inja autoescape always on | `ViewTest` |
| `extract()` + `include` | JSON data only; names validated inside `views/` | `ViewTest` |
| No CSRF | `CsrfMiddleware`, 419 on mismatch | `MiddlewareTest` |
| No sessions | HMAC-signed cookie, `HttpOnly`, `SameSite=Lax`, `Secure` in production, 2 hour expiry | `MiddlewareTest` |
| No error handling | Exceptions become 500; details only outside production | `AppTest` |
| No security headers | `nosniff`, `DENY`, referrer policy, CSP, opt-in HSTS with `strictTransport()` | `MiddlewareTest`, `HardeningTest` |
| Static files | `public/` only; `..`, escapes and dotfiles refused (except `.well-known`) | `MiddlewareTest`, `HardeningTest` |
| Open redirects | Redirect-back and `Auth::intended` only follow same-site paths | `HardeningTest` |
| Login timing | `Password::check` hashes a decoy when the user is unknown | `HardeningTest` |
| SQL injection | Prepared statements only; validated identifiers and operators | `QueryTest`, `MySqlTest` |
| Mass assignment | `fill()` copies only `fillable` columns | `ModelTest` |
| Live channels | Names validated; slow subscribers dropped after 1,000 queued events; open streams capped by `LIVE_MAX_STREAMS` | `LiveTest`, `HardeningTest` |

The query, `.env` and request parsers also have libFuzzer targets (`cmake --preset fuzz`).

TLS is expected to terminate at a reverse proxy such as Caddy or nginx. Behind it, set `TRUST_PROXY=true` so rate limits see real client addresses.

Any client can subscribe to any live channel by name, so never publish private data on a guessable channel; render private regions with `data-live-src` and `refresh`, which re-fetch through your own authenticated routes.
