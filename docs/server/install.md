---
id: server-install
title: Building, Installing & Updating TortoiseBots
category: server
summary: How to build, compile, and configure TortoiseBots natively with the Tortoise WoW core, and verify your running build version.
tags: [server, install, build, cmake, compile, update, version]
relates_to:
  - server-configuration
  - server-bot-pool
  - server-dashboard
---

# Building, Installing & Updating TortoiseBots

TortoiseBots compiles natively as an in-tree module for the Tortoise WoW 1.18.1 server core. This page covers cloning the module, compiling with CMake, config file and database setup, and checking which version is running.

For the custom Turtle VMaNGOS checkout, use the [port guide](../developers/vmangos-port.md) for its build and migration procedure.

For what the settings mean, see [How configuration works](configuration.md).

## Prerequisites

A working build environment meeting the [`tortoise-wow`](https://github.com/tortoise-wow/tortoise-wow) repository requirements on the `main` branch.

## Quick Build & Installation

From the root of your `tortoise-wow` server checkout:

### 1. Clone the Module

Clone TortoiseBots into the `modules/` directory:

```bash
git clone https://gitlab.com/tortoisebots/TortoiseBots.git modules/TortoiseBots
```

### 2. Configure with CMake

```bash
cmake -B build \
  -DMODULES=static \
  -DMODULE_TORTOISEBOTS=static
```

| CMake Option | Purpose |
| :--- | :--- |
| `MODULES` | Static module linkage into the core executable. |
| `MODULE_TORTOISEBOTS` | Selects TortoiseBots as the active native bot engine. |

### 3. Compile the Server

```bash
cmake --build build -j"$(nproc)"
```

### 4. Install Binaries and Assets

```bash
cmake --install build
```

## Configuration Files and Database Migrations

### Configuration Files

On install:

- `aiplayerbot.conf.dist` is installed next to `mangosd.conf`. On the first install only, `aiplayerbot.conf` is created from it. Later installs keep your edited file.
- `modules/tortoise_bots.conf` is created from the `conf/tortoise_bots.conf.dist` template the same way: created once, never overwritten.

### SQL Migrations

Module database updates live in `data/sql/world/` and `data/sql/character/` of the module source tree. On the **original Turtle host**, the automatic database updater reads these directories and applies pending migrations at startup when enabled. On the **active custom VMaNGOS host** (`Ildourol/core`), the core's `[ModuleSQL]` runner (disabled by default) explicitly skips `TortoiseBots`; character migrations must be staged outside both checkouts, applied in filename order, verified, and registered in `characters.module_migrations` as `<id>_char.sql` under module `TortoiseBots` (not `characters.migrations`). Follow the [port guide](../developers/vmangos-port.md) for the staged procedure and never replay original module world SQL on the converted snapshot.

> Caution: updater behavior differs by host. The original Turtle updater tracks content hashes and can re-run a changed file, and both hosts may apply pending files found in configured roots (for example after a crash, stale container or restored database). Neither makes DDL transactional, and content re-run is never permission to edit an applied migration: never edit, rename or delete an applied migration; add a new forward migration. If your world database holds custom or hand-applied rows, back it up and confirm the pending list first (or disable auto-update and apply reviewed migrations manually). See [`CONTRIBUTING.md`](../../CONTRIBUTING.md) and [`AGENTS.md`](../../AGENTS.md).

## Verifying Your Build Version

The version comes from the repository root `TORTOISEBOTS_VERSION.txt` file, written by the release workflow on every release. If the file is unreadable or absent, the build reports `dev`.

Four ways to check the running version:

| Verification Method | Where to Look | Expected Output |
| :--- | :--- | :--- |
| **Server startup log** | Server console or `Server.log` | `TortoiseBots <version> (AI enabled\|disabled)`, plus the author/source attribution line. |
| **In-game chat command** | `.bot version` (aliases `.bot v`, `.bot about`, `.bot credits`) | `TortoiseBots <version>`, `TBM:VERSION|<version>`, and the author attribution line. |
| **Addon roster reply** | Addon roster responses carrying `TBM:VERSION|<version>` | The addon shows the server version from this line (shows `server ?` when the connected module never sends it). |
| **Git release tags** | Git repository tags | Semver release tags (e.g. `v1.4.0`), alongside older per-merge `<UTC date>-v<N>` build tags. |

If the log shows `dev`, the build had no readable root `TORTOISEBOTS_VERSION.txt` file.

## Updating TortoiseBots

1. Pull the latest module code:
   ```bash
   cd modules/TortoiseBots
   git pull origin main
   ```
2. From the core repository root, recompile and reinstall:
   ```bash
   cd ../..
   cmake --build build -j"$(nproc)"
   cmake --install build
   ```
3. Restart `mangosd`. On the original Turtle host the auto-updater applies new SQL migrations automatically when enabled; on the active VMaNGOS host follow the staging/`module_migrations` procedure in the port guide, and your `aiplayerbot.conf` settings stay intact. If the database may hold custom content or a stale container may have rendered an old config, check the pending migrations first (or set `Database.AutoUpdate.Enabled = 0` and apply reviewed SQL by hand).
4. If the update adds new settings, check `aiplayerbot.conf.dist` and merge the keys you want.
