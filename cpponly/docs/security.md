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
| No security headers | `nosniff`, `DENY`, referrer policy, CSP | `MiddlewareTest` |
| Static files | `public/` only; `..` and escapes refused | `MiddlewareTest` |
| SQL injection | Prepared statements only; validated identifiers and operators | `QueryTest`, `MySqlTest` |
| Mass assignment | `fill()` copies only `fillable` columns | `ModelTest` |
| Live channels | Names validated; slow subscribers dropped after 1,000 queued events | `LiveTest` |

The query, `.env` and request parsers also have libFuzzer targets (`cmake --preset fuzz`).

TLS is expected to terminate at a reverse proxy such as Caddy or nginx.
