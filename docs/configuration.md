# Configuration

Settings come from `.env` in the site root, and real environment variables override them.

| Key | Default | Meaning |
| --- | --- | --- |
| `APP_NAME` | `cpponly` | Shown in views as `app_name` |
| `APP_ENV` | `production` | Anything else shows error details and drops `Secure` from cookies |
| `APP_KEY` | required | 32+ characters; signs session cookies (`only key` makes one) |
| `APP_HOST` | `127.0.0.1` | Listen address |
| `APP_PORT` | `8080` | Listen port |
| `APP_THREADS` | CPU count | Network threads |
| `WORKER_THREADS` | `0` | Handler threads; `0` runs handlers on the network threads. Set it when handlers wait on slow queries or APIs |
| `SHUTDOWN_GRACE` | `10` | Seconds to finish in-flight requests after SIGINT or SIGTERM |
| `TRUST_PROXY` | `false` | Take the client address from the last `X-Forwarded-For` entry. Set it to `true` behind your own proxy, or every client shares one rate limit; never when the port is reachable directly |
| `VIEW_CACHE` | on in production | Parse each template once and keep it |
| `SESSION_DRIVER` | `memory` | `database` keeps sessions in MySQL (the website example reads this) |
| `SESSION_LIFETIME` | `120` | Session lifetime in minutes |
| `ACCESS_LOG` | `true` | One log line per request (the website example reads this) |
| `VIEW_PATH` | `views` | View folder, relative to the site root |
| `MAX_BODY_BYTES` | `1048576` | Larger bodies get 413 |
| `MAX_HEADER_BYTES` | `8192` | Larger headers get 431 |
| `REQUEST_TIMEOUT` | `30` | Seconds to read or write a request |
| `LIVE_RELOAD` | `true` | Reload open pages on file changes (never in production) |
| `LIVE_MAX_STREAMS` | `1000` | Most open `/_live` streams; more get 503 with `Retry-After`. `0` means no limit |
| `DB_HOST`, `DB_PORT` | `127.0.0.1`, `3306` | MySQL or MariaDB server |
| `DB_DATABASE`, `DB_USERNAME`, `DB_PASSWORD` | none | Database login; the website turns the guestbook on when `DB_DATABASE` is set |
| `DB_POOL` | `8` | Most connections kept open |
| `DB_POOL_TIMEOUT` | `10` | Seconds to wait for a free connection before the request fails with 500 |

`.env` supports `KEY=value`, `export KEY=value`, `"quoted"` and `'quoted'` values, `#` comments and ` # trailing comments`.

```cpp
config.get("APP_NAME", "fallback");
config.getInt("APP_PORT", 8080);
config.getBool("FEATURE_X", false);
config.require("APP_KEY");
```

The site root is the first argument to the website binary (`only run` passes it), so the process can start from any directory.
