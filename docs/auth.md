# Users and login

cpponly has the parts for accounts, and the website example puts them together (`src/controllers/AuthController.cpp`).

## Passwords

```cpp
const auto stored = only::Password::hash(password);
if (only::Password::verify(attempt, stored)) { }
if (only::Password::needsRehash(stored)) { }
if (only::Password::check(attempt, user ? std::optional(user->password) : std::nullopt)) { }
```

Hashes use scrypt (OpenSSL) with a random 16-byte salt, stored as `scrypt$logN$r$p$salt$hash`. The default cost is N=2^16, r=8, p=2 (about 64 MB of memory per hash). Comparison is constant time. `needsRehash` tells you when a stored hash uses an older cost, so you can upgrade it at the next login. `check` takes an optional hash: with no hash it still runs scrypt against a decoy and returns false, so a login form takes the same time whether or not the email exists.

## Login and logout

```cpp
only::Auth::login(request, std::to_string(user.get<std::int64_t>("id")));
only::Auth::logout(request);
only::Auth::id(request);
only::Auth::check(request);
```

`login` gives the session a new id (the old one is deleted) to stop session fixation, and rotates the CSRF token. `logout` throws the whole session away.

## Protected routes

Route groups take a prefix and middleware that only runs for routes in the group:

```cpp
router.group("/account", {std::make_shared<only::RequireAuthMiddleware>("/login")}, [&](only::Router& members) {
    members.get("", only::Router::action(auth, &AuthController::account));
});
```

Guests get a 303 to the login page, and the page they wanted is kept in the session as `_intended`. JSON clients get 401. After a successful login, `return only::Auth::intended(request, "/account");` sends the user back there, and falls back when the stored target is not a same-site path (`//host` and `/\host` are refused).

## Rate limits

```cpp
router.group("", {std::make_shared<only::RateLimitMiddleware>(10, std::chrono::minutes(1), "auth")}, [&](only::Router& limited) {
    limited.post("/login", ...);
});
```

Counts are per client address and name, in a fixed window, kept in memory (per process). Over the limit the answer is 429 with `Retry-After`; every answer carries `X-RateLimit-Limit` and `X-RateLimit-Remaining`. Behind a reverse proxy set `TRUST_PROXY=true` so the client address is the real one.

## Sessions in MySQL

```cpp
auto store = std::make_shared<only::db::MySqlSessionStore>(only::db::Database::mysql(config), std::chrono::hours(2));
store->createTable();
app.use(std::make_shared<only::SessionMiddleware>(store, only::Signer(config.require("APP_KEY")), config.isProduction()));
```

Sessions then survive restarts and are shared between processes. The table is `cpponly_sessions`; expired rows are cleaned up as new ones are written. A session is only written when it changed, and its expiry is only extended once half the lifetime has passed, so reading pages costs one `SELECT`.
