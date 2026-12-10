# Getting started

## Install the tools

Ubuntu 24.04:

```
sudo apt-get install -y cmake ninja-build g++ libboost-dev nlohmann-json3-dev libssl-dev catch2
```

macOS (Homebrew): `brew install cmake ninja boost nlohmann-json openssl catch2`.

With vcpkg instead: set `VCPKG_ROOT` and use the `vcpkg` preset; `vcpkg.json` pins the registry baseline.

## Build cpponly and the only CLI

```
git clone https://github.com/Pixako-oss/cpponly.git
cd cpponly
cmake --preset release
cmake --build --preset release
sudo cmake --install build/release
```

This installs the library (`find_package(cpponly)`), the `only` command and the website skeleton from `skeleton/`.

## Create a website

```
only new my-site
cd my-site
only run
```

`only new` copies the skeleton, names the CMake project and `vcpkg.json` after your site, and writes `.env` with a fresh `APP_KEY`. `only run` builds with CMake and starts the server on http://127.0.0.1:8080.

## only commands

| Command | What it does |
| --- | --- |
| `only new <name> [dir]` | Create a website from the skeleton |
| `only setup` | Create `.env` from `.env.example` with a new `APP_KEY` (same job as `php only setup`) |
| `only key` | Print a new random `APP_KEY` |
| `only build [--release]` | Build assets, then `cmake --preset` and `cmake --build --preset` |
| `only assets` | Minify `assets/` into `public/build/` |
| `only migrate` | Run new `database/migrations/*.sql` files |
| `only run [--release]` | Build, then start the site |
| `only add <port>` | Add a vcpkg port to `vcpkg.json` |

The CLI starts programs with an argument list (`posix_spawnp`), never through a shell, and only accepts package names matching `[a-z0-9]+(-[a-z0-9]+)*`.
