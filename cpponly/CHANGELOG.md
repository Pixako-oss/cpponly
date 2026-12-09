# Changelog

## 0.2.0

- MySQL and MariaDB support (Boost.MySQL): connection pool, transactions, prepared statements only.
- Query builder and `Model<T>` with find, where chains, create, fill (fillable only), save of changed columns, remove, timestamps, hidden columns and `findOrFail` as a 404.
- `HttpError` exceptions map to responses; `Container` for services.
- Live-updating pages over server-sent events: `app.enableLive()`, `data-live` regions, `patch`, `refresh`, `reload`, and auto-reload during development.
- Asset pipeline: `only assets` (and `only build`) minifies CSS and JavaScript into hashed files with a manifest, and `asset()` in templates.
- `only migrate` runs SQL migrations once each.
- Website example: live click counter and a database guestbook.
- 70 tests, including a real MariaDB test in CI.

## 0.1.0

First release of cpponly, the C++20 rewrite of Phponly.

- Library `cpponly::cpponly` with App, Router (params, 404, 405), Request, Response, Config (.env plus environment), inja views with autoescape, middleware pipeline.
- Boost.Beast HTTP/1.1 server with keep-alive, HEAD, body and header limits, timeouts.
- Signed-cookie sessions with expiry, CSRF protection, secure headers, static files.
- `only` CLI: new, setup, key, build, run, add, all without a shell.
- Website skeleton as a separate application that links the library.
- Docker image, systemd unit, Caddy example.
- 45 Catch2 tests (unit, middleware, CLI, live HTTP), ASan/UBSan preset, three libFuzzer targets.
