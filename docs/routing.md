# Routing, controllers and middleware

## Routes

```cpp
app.router().get("/", only::Router::action(home, &HomeController::index));
app.router().post("/posts", only::Router::action(posts, &PostController::store));
app.router().get("/posts/{id}", only::Router::action(posts, &PostController::show));
app.router().get("/healthz", [](only::Request&) { return only::Response::text("ok"); });
```

- Routes match the decoded path only; the query string never takes part.
- `{name}` segments are read with `request.param("name")`.
- Trailing slashes are ignored, and HEAD is answered by the GET route without a body.
- No route: 404, rendered from `views/404.html` when it exists.
- Known path, wrong method: 405 with an `Allow` header.

## Controllers

A controller is a plain class with `only::Response method(only::Request&)` members. Give it what it needs in its constructor:

```cpp
class PostController {
public:
    explicit PostController(const only::View& view);
    only::Response show(only::Request& request);
};
```

## Request

| Call | Returns |
| --- | --- |
| `path()`, `method()`, `target()` | Decoded path, method, raw target |
| `query("page")` | `std::optional<std::string>` |
| `input("name")` | Form field from an urlencoded body |
| `header("X-Thing")`, `cookie("name")` | Case-insensitive header, cookie value |
| `param("id")` | Route parameter |
| `session()` | Current `only::Session*` when `SessionMiddleware` is on |
| `attribute("csrf_token")` | Values set by middleware |

## Response

`Response::html`, `text`, `json`, `redirect`, or `View::render`. Add headers with `header()` and cookies with `cookie(only::Cookie(...))`.

## Middleware

Implement `only::Middleware::handle(Request&, const Next&)` and register it with `app.use(...)`. Middleware runs in registration order around the router. The website registers, in order: secure headers, static files, sessions, CSRF.
