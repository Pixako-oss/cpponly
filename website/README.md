# website

The starter website for cpponly. It is a separate application that links the cpponly library (`cpponly::cpponly`).

```
../cpponly/build/dev/only run
```

or by hand:

```
cp .env.example .env
openssl rand -hex 32
cmake --preset dev
cmake --build --preset dev
./build/dev/website .
```

Put the key from `openssl rand -hex 32` into `APP_KEY` in `.env`.

Then open http://127.0.0.1:8080. Open it in two windows and press Click to see live updates.

For the guestbook and accounts (register, sign in, account page), fill in the `DB_*` keys in `.env` and run `only migrate`. Add `SESSION_DRIVER=database` to keep sessions in MySQL across restarts.

The build uses an installed cpponly (`find_package(cpponly)`) when one is available, and otherwise builds `../cpponly` as a subdirectory.

| Folder | Holds |
| --- | --- |
| `src/main.cpp` | Builds the app, adds middleware, starts the server |
| `src/Routes.cpp` | Route table |
| `src/controllers/` | Controllers |
| `src/models/` | Database models |
| `src/services/` | Services (click counter, guestbook) |
| `assets/` | CSS and JavaScript sources, built into `public/build/` |
| `database/migrations/` | SQL migrations for `only migrate` |
| `views/` | inja templates |
| `public/` | Static files |
| `deploy/` | systemd unit and Caddy example |
| `Dockerfile` | Container image (build from the repository root) |

This folder is also the skeleton that `only new` copies.
