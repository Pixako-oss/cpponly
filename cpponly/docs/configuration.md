# Configuration

Settings come from `.env` in the site root, and real environment variables override them.

| Key | Default | Meaning |
| --- | --- | --- |
| `APP_NAME` | `cpponly` | Shown in views as `app_name` |
| `APP_ENV` | `production` | Anything else shows error details and drops `Secure` from cookies |
| `APP_KEY` | required | 32+ characters; signs session cookies (`only key` makes one) |
| `APP_HOST` | `127.0.0.1` | Listen address |
| `APP_PORT` | `8080` | Listen port |
| `APP_THREADS` | CPU count | Server worker threads |
| `VIEW_PATH` | `views` | View folder, relative to the site root |
| `MAX_BODY_BYTES` | `1048576` | Larger bodies get 413 |
| `MAX_HEADER_BYTES` | `8192` | Larger headers get 431 |
| `REQUEST_TIMEOUT` | `30` | Seconds to read or write a request |
| `LIVE_RELOAD` | `true` | Reload open pages on file changes (never in production) |
| `DB_HOST`, `DB_PORT` | `127.0.0.1`, `3306` | MySQL or MariaDB server |
| `DB_DATABASE`, `DB_USERNAME`, `DB_PASSWORD` | none | Database login; the website turns the guestbook on when `DB_DATABASE` is set |
| `DB_POOL` | `8` | Most connections kept open |

`.env` supports `KEY=value`, `export KEY=value`, `"quoted"` and `'quoted'` values, `#` comments and ` # trailing comments`.

```cpp
config.get("APP_NAME", "fallback");
config.getInt("APP_PORT", 8080);
config.getBool("FEATURE_X", false);
config.require("APP_KEY");
```

The site root is the first argument to the website binary (`only run` passes it), so the process can start from any directory.
