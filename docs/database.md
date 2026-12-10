# Database, models and services

cpponly talks to MySQL and MariaDB through Boost.MySQL. Every value goes through a prepared statement, and table and column names must match `[A-Za-z_][A-Za-z0-9_]*`, so user input can never become SQL.

## Connecting

```
DB_HOST=127.0.0.1
DB_PORT=3306
DB_DATABASE=my_site
DB_USERNAME=my_site
DB_PASSWORD=secret
DB_POOL=8
DB_POOL_TIMEOUT=10
```

```cpp
only::db::Database::setDefault(only::db::Database::mysql(app.config()));
```

`Database` keeps a pool of up to `DB_POOL` connections and drops a connection that failed. When all connections are busy for `DB_POOL_TIMEOUT` seconds, the query throws instead of waiting forever.

## Models

```cpp
class Post : public only::db::Model<Post> {
public:
    static constexpr std::string_view table = "posts";
    static inline const std::vector<std::string> fillable = {"title", "body"};
    static inline const std::vector<std::string> hidden = {"secret_note"};
    static constexpr bool timestamps = true;

    std::string title() const { return get<std::string>("title"); }
};
```

| Call | What it does |
| --- | --- |
| `Post::find(1)` | `std::optional<Post>` by primary key |
| `Post::findOrFail(id)` | Throws `HttpError(404)`, which renders the 404 page |
| `Post::all()` | Every row |
| `Post::where("title", "like", "C++%").orderBy("id", "desc").limit(10).get()` | Query chain returning `std::vector<Post>` |
| `.first()`, `.firstOrFail()`, `.count()`, `.update({...})`, `.remove()`, `.latest()` | Other chain endings |
| `Post::create({{"title", "Hi"}})` | Insert and return the saved model |
| `post.fill(request).save()` | Copies only `fillable` form fields, then inserts or updates |
| `post.set("title", "New").save()` | Updates only the changed columns |
| `post.remove()` | Deletes the row |
| `post.get<int>("views")`, `post.optional<std::string>("subtitle")`, `post["title"]` | Read columns |
| `post.toJson()` | JSON without `hidden` columns |

Optional settings: `primaryKey` (default `id`), `timestamps` (fills `created_at` and `updated_at`), `fillable`, `hidden`.

Every call takes an optional `Executor&` as its last argument, which is how transactions work:

```cpp
db->transaction([](only::db::Executor& tx) {
    auto order = Order::create({{"total", 25.0}}, tx);
    Stock::where("sku", "A1", tx).update({{"reserved", 1}});
});
```

An exception inside the transaction rolls it back.

## Query builder

`only::db::Query("posts").where(...).toSelect()` gives the SQL and its parameters, and `.get(executor)` runs it. `db->run(sql, params)` runs raw SQL with `?` placeholders.

## Migrations

Put `.sql` files in `database/migrations/` (`001_create_posts.sql`, `002_...`) and run `only migrate`. Each file runs once, in name order, and is recorded in `cpponly_migrations`.

## Services

`app.services()` is a small container for shared objects:

```cpp
app.services().singleton<Mailer>([](only::Container&) { return std::make_shared<Mailer>(); });
app.services().singleton<Signup>([](only::Container& c) { return std::make_shared<Signup>(c.get<Mailer>()); });
auto signup = app.services().get<Signup>();
```

Singletons are built on first use. `Config` and the live `Broadcaster` are registered already. The website's `GuestbookService` shows the pattern: a model, a service that holds the rules, and a controller that calls the service.
