# Live-updating pages

cpponly pushes HTML to open pages with server-sent events. No page needs a framework, and the client script is about 1 KB.

## Turn it on

```cpp
app.enableLive();
```

This serves `/_live` (the event stream) and `/_cpponly/live.js` (the client). Add the script to your layout and name the channels a page listens to:

```html
<script src="/_cpponly/live.js" data-channels="home" defer></script>
```

## Mark live regions

```html
<p data-live="clicks">{% include "partials/clicks.html" %}</p>
```

## Push updates

```cpp
app.live().patch("home", "clicks", view.renderToString("partials/clicks", {{"clicks", count}}));
```

Every page on the `home` channel replaces the inside of `data-live="clicks"` with the new HTML. The HTML comes from your templates, so it is escaped like any other render.

Other pushes:

| Call | Effect in the browser |
| --- | --- |
| `patch(channel, target, html)` | Replace the region's HTML |
| `refresh(channel, target)` | The region fetches its `data-live-src` URL again |
| `publish(channel, event, data)` | Custom event; listen with `document.addEventListener("cpponly:message", ...)` for plain messages |
| `reload()` | Every open page reloads |

## Forms without page loads

The website's `assets/app.js` sends forms marked `data-live-submit` with `fetch` and an `X-Live` header. Controllers answer 204 to those and 303 to normal form posts, so the page still works without JavaScript.

## Auto-reload while developing

When `APP_ENV` is not `production` (and `LIVE_RELOAD` is not `false`), cpponly watches `views/` and `public/` and reloads open pages when a file changes. Run `only assets` after editing `assets/` and the pages reload with the new build.

## Limits

Each connection is a coroutine, not a thread. A subscriber that falls more than 1,000 events behind is disconnected, and idle streams get a ping every 15 seconds. Behind nginx, `X-Accel-Buffering: no` is already set; Caddy needs no change.
