# Deployment

## Docker

From the repository root:

```
docker build -f website/Dockerfile -t my-site .
docker run -p 8080:8080 -e APP_KEY=$(only key) my-site
```

A build stage compiles the site; the final Ubuntu 24.04 stage (about 130 MB) holds only the binary, `views/` and `public/`, and runs as a non-root `cpponly` user, with `APP_ENV=production` and `APP_HOST=0.0.0.0`.

## systemd

1. Build: `only build --release`.
2. Copy `build/release/<site>`, `views/`, `public/` and `.env` to `/srv/website`, and rename the binary to `website`.
3. Install `website/deploy/website.service` to `/etc/systemd/system/` and run `systemctl enable --now website`.

The unit runs as the `cpponly` user with a read-only system, private temp and no capabilities.

## TLS

Run Caddy (`website/deploy/Caddyfile`) or nginx in front and keep the site on `127.0.0.1`.

## Health checks

The skeleton serves `GET /healthz` with `ok`.

## Performance

A first measurement on a 4-core cloud VM (release build, `ab -k -c 50`): about 59,000 requests per second for `/healthz` and 36,000 for the rendered home page with sessions and CSRF on.
