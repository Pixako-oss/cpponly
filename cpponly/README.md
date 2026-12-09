# cpponly

cpponly is the C++20 successor of Phponly: a small web framework shipped as a library that a website application links against.

## What is in it

| Piece | Header |
| --- | --- |
| Application, middleware pipeline, error handling | `cpponly/App.hpp` |
| HTTP server (Boost.Beast, hidden behind `only::Server`) | `cpponly/BeastServer.hpp` |
| Request, Response, Cookie | `cpponly/Request.hpp`, `cpponly/Response.hpp`, `cpponly/Cookie.hpp` |
| Router with `{param}` segments, 404 and 405 | `cpponly/Router.hpp` |
| Views (inja templates, HTML escaping always on) | `cpponly/View.hpp` |
| `.env` and environment config | `cpponly/Config.hpp` |
| MySQL/MariaDB, models, query builder | `cpponly/db/*.hpp` |
| Service container | `cpponly/Container.hpp` |
| Live-updating pages (server-sent events) | `cpponly/live/*.hpp` |
| Signed-cookie sessions, CSRF, secure headers, static files | `cpponly/*Middleware.hpp` |

`#include <cpponly/cpponly.hpp>` pulls in everything. The `only` CLI (`cli/`) creates, builds and runs sites.

## Documentation

- [Getting started and the only CLI](docs/getting-started.md)
- [Routing, controllers and middleware](docs/routing.md)
- [Views](docs/views.md)
- [Configuration](docs/configuration.md)
- [Database, models and services](docs/database.md)
- [Forms, validation, uploads and pagination](docs/forms.md)
- [Users, login and rate limits](docs/auth.md)
- [Live-updating pages](docs/live.md)
- [CSS and JavaScript building](docs/assets.md)
- [Security](docs/security.md)
- [Deployment](docs/deployment.md)
- [Performance](docs/performance.md)
- [Changelog](CHANGELOG.md)

## Building

Requirements: CMake 3.25+, a C++20 compiler (GCC 13+, Clang 17+), Boost 1.83+ (headers, including Beast and MySQL), nlohmann/json 3.11+, OpenSSL, Catch2 3 for tests. inja 3.5 is used from the system when found, otherwise fetched at a pinned commit.

```
cmake --preset dev
cmake --build --preset dev
ctest --preset dev
```

The MySQL test runs when `CPPONLY_TEST_MYSQL=1` and `DB_DATABASE`, `DB_USERNAME`, `DB_PASSWORD` point at a scratch database; otherwise it is skipped.

The `asan` preset runs the same suite with AddressSanitizer and UBSan, and the `fuzz` preset (Clang) builds libFuzzer targets for the query, `.env` and request parsers. The `vcpkg` preset uses `vcpkg.json` (baseline pinned) when `VCPKG_ROOT` is set.

## Using it from an application

Either install it and use `find_package`:

```
cmake --preset release && cmake --build --preset release && cmake --install build/release --prefix /opt/cpponly
```

```cmake
find_package(cpponly 0.2 CONFIG REQUIRED)
target_link_libraries(my_site PRIVATE cpponly::cpponly)
```

or add it as a subdirectory, which is what `../website` falls back to.

## Security defaults

- Routes match the decoded path only, never the query string.
- Unknown routes are real 404s; a known path with the wrong method is a 405 with `Allow`.
- View names must match `[A-Za-z0-9_-]+(/...)*` and resolve inside the view root; templates get data, not variables in scope.
- Template output is HTML-escaped.
- Session cookies are HMAC-SHA256 signed with `APP_KEY` (32+ characters), `HttpOnly`, `SameSite=Lax`, `Secure` in production.
- POST, PUT, PATCH and DELETE need the session CSRF token in `_token` or `X-CSRF-Token`, otherwise 419.
- Exceptions become a 500; details are shown only when `APP_ENV` is not `production`.
- Request limits: 1 MiB body, 8 KiB headers, 30 s timeout (`MAX_BODY_BYTES`, `MAX_HEADER_BYTES`, `REQUEST_TIMEOUT`).
