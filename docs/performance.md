# Performance

What cpponly does for speed, and what you can tune.

- Templates are parsed once and kept when `VIEW_CACHE` is on (the default in production). Rendering then runs in parallel under a shared lock. The asset manifest is re-read only when its file changes.
- Static files up to 2 MB are kept in memory (64 MB in total) and re-checked with one `stat` per request. Every file has an `ETag`, and `If-None-Match` gets a 304 with no body. Files under `/build/` are cached by browsers for a year, since their names carry a content hash.
- Each database connection keeps its prepared statements (up to 256), so a repeated query skips the prepare round trip.
- Sessions are written only when they change, and a cookie is only sent when the session is new or its id changed.
- Response bodies move into the socket write instead of being copied. No regular expressions run per request.

## Worker threads

By default handlers run on the network threads, which is fastest when handlers are quick. If handlers wait on slow queries or other services, set `WORKER_THREADS` (for example to 4 times the CPU count): handlers then run on their own pool, and network threads keep serving static files and other requests.

## Measured

Website example, release build, `ab -k -c 50 -n 30000` on 4 cores, access log off:

| Route | 0.2.0 | 0.3.0 |
| --- | --- | --- |
| `/healthz` | 49,256 req/s | 51,543 to 54,204 req/s |
| `/` page, no database | 17,046 req/s | 26,451 to 33,493 req/s |
| CSS file | 66,685 req/s | 72,046 to 76,305 req/s |
| `/` page with guestbook query (MariaDB) | 7,542 req/s | 9,066 req/s; 10,204 with `WORKER_THREADS=16` |
