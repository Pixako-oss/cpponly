# CSS and JavaScript building

Put source files in `assets/`. `only build` (or `only assets` on its own) writes minified copies to `public/build/` with a content hash in each name, plus `public/build/manifest.json`.

```
assets/app.css      ->  public/build/app.b6ebed8418.css
assets/app.js       ->  public/build/app.b7c86a6064.js
assets/img/logo.svg ->  public/build/img/logo.4c1f09e2aa.svg
```

In templates, `asset()` looks the name up in the manifest:

```html
<link rel="stylesheet" href="{{ asset("app.css") }}">
<script src="{{ asset("app.js") }}" defer></script>
```

Files under `/build/` are served with `Cache-Control: public, max-age=31536000, immutable`; a changed file gets a new name, so browsers never see a stale copy.

## What the minifiers do

- CSS: removes comments (keeps `/*! ... */`), collapses whitespace, drops spaces around `{ } ; , >`, and drops the last `;` in a block. Strings, `url(...)` and spaces inside `calc()` and media queries are kept.
- JavaScript: removes comments (keeps `/*! ... */`) and spaces that are not needed. Strings, template literals and regular expressions are kept as written, and line breaks stay, so automatic semicolon insertion still works. It does not rename variables.

The JavaScript minifier was checked on 150 real library files with `node --check`; underscore.js shrinks by 48% and still passes a behaviour check. For heavier bundling, run esbuild or similar and put its output in `assets/`.

Other files in `assets/` (images, fonts) are copied with hashed names. `public/build/` is generated, so keep it out of git.
