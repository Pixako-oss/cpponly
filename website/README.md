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

Then open http://127.0.0.1:8080.

The build uses an installed cpponly (`find_package(cpponly)`) when one is available, and otherwise builds `../cpponly` as a subdirectory.

| Folder | Holds |
| --- | --- |
| `src/main.cpp` | Builds the app, adds middleware, starts the server |
| `src/Routes.cpp` | Route table |
| `src/controllers/` | Controllers |
| `views/` | inja templates |
| `public/` | Static files |
| `deploy/` | systemd unit and Caddy example |
| `Dockerfile` | Container image (build from the repository root) |

This folder is also the skeleton that `only new` copies.
