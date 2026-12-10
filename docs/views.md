# Views

Views are [inja](https://github.com/pantor/inja) templates in `views/`, named without `.html`.

```cpp
return view.render("posts/show", {{"title", post.title}, {"csrf_token", request.attribute("csrf_token").value_or("")}});
```

```html
{% extends "layout.html" %}
{% block content %}
<h1>{{ title }}</h1>
<form method="post" action="/posts">
    <input type="hidden" name="_token" value="{{ csrf_token }}">
</form>
{% endblock %}
```

- Every `{{ value }}` is HTML-escaped; there is no raw output switch.
- Names must match `[A-Za-z0-9_-]+(/[A-Za-z0-9_-]+)*` and resolve inside `views/`, so a name can never reach another file.
- Templates receive a JSON object; nothing from C++ scope leaks in.
- `app_name` is shared with every view from `APP_NAME`.
- A variable the template uses but the data lacks is an error, not an empty string.
- Templates are read from disk on each render, so edits show up without rebuilding.
