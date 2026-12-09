# Changelog

## 0.1.0

First release of cpponly, the C++20 rewrite of Phponly.

- Library `cpponly::cpponly` with App, Router (params, 404, 405), Request, Response, Config (.env plus environment), inja views with autoescape, middleware pipeline.
- Boost.Beast HTTP/1.1 server with keep-alive, HEAD, body and header limits, timeouts.
- Signed-cookie sessions with expiry, CSRF protection, secure headers, static files.
- `only` CLI: new, setup, key, build, run, add, all without a shell.
- Website skeleton as a separate application that links the library.
- Docker image, systemd unit, Caddy example.
- 45 Catch2 tests (unit, middleware, CLI, live HTTP), ASan/UBSan preset, three libFuzzer targets.
