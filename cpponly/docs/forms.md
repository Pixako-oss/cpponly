# Forms, JSON and uploads

## Input

`request.input("name")` reads urlencoded forms, JSON bodies and multipart forms alike. `request.all()` returns every field as JSON, and `request.json()` the parsed JSON body. A malformed JSON body is a 400.

## Validation

```cpp
const auto data = request.validate({{"email", "required|email"}, {"password", "required|min:8|confirmed"}});
```

Rules: `required`, `email`, `integer`, `numeric`, `min:n`, `max:n` (length for text, value for numbers), `in:a,b`, `confirmed` (needs `field_confirmation`), `alpha_dash`. `validate` returns only the validated fields.

When validation fails:

- Browsers are sent back (303 to the same-host `Referer`, else `/`). The errors and the old input (minus anything named like a password, and `_token`) are flashed into the session.
- JSON clients (`Accept: application/json`, JSON bodies, live forms) get 422 with `{"message", "errors": {"field": ["..."]}}`.

You can also throw `only::ValidationError(errors, old)` yourself, for example for "wrong password".

## Showing errors

Every view rendered with `view.render(request, ...)` gets `errors`, `old`, `flash` and `csrf_token`:

```html
<input name="email" value="{{ default(old.email, "") }}">
{% if existsIn(errors, "email") %}<p class="error">{{ errors.email.0 }}</p>{% endif %}
```

## Flash messages

```cpp
request.session()->flash("status", "Saved!");
return only::Response::redirect("/", 303);
```

The next page shows it as `flash`, and the one after does not.

## Uploads

```cpp
if (const auto avatar = request.file("avatar")) {
    const auto path = avatar->store(app.config().root() / "storage" / "avatars");
}
```

`UploadedFile` has `filename()`, `contentType()`, `size()`, `extension()` and `content()`. `store` writes the file under a random name (keeping a cleaned-up extension), never the name the client sent. Raise `MAX_BODY_BYTES` for larger uploads.

## Pagination and relations

```cpp
class User : public only::db::Model<User> {
public:
    static constexpr std::string_view table = "users";
    only::db::ModelQuery<Message> messages() const { return hasMany<Message>("user_id"); }
};

const auto page = user.messages().latest("id").paginate(request, 20);
```

`paginate(request, perPage)` reads `?page=`, clamps it to the real range, and returns items plus `total`, `page`, `lastPage()`. `page.toJson()` gives `data`, `total`, `page`, `per_page`, `last_page`, `prev_page` and `next_page` for templates. `belongsTo<Other>("other_id")` and `hasOne<Other>("fk")` return an optional model.
