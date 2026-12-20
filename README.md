# TortoiseBots Extended

[![Turtle WoW](https://img.shields.io/badge/Turtle_WoW-1.18.1-228B22)](https://github.com/Ildourol/core)
[![Host](https://img.shields.io/badge/Host-VMaNGOS-blue)](https://github.com/Ildourol/core)
[![Module](https://img.shields.io/badge/C%2B%2B-native_module-00599C)](TortoiseBots.cmake)
[![Upstream](https://img.shields.io/badge/Upstream-TortoiseBots-orange)](https://gitlab.com/tortoisebots/TortoiseBots)

**TortoiseBots Extended** is an independently maintained, native C++ playerbot module based on [TortoiseBots by Sagiroth](https://gitlab.com/tortoisebots/TortoiseBots), adapted for the [Ildourol Turtle WoW 1.18.1 VMaNGOS core](https://github.com/Ildourol/core).

**Active development branch: `vmangos-bots`.** The bot implementation is kept separate from the core so the server can build and run without it. This fork focuses on VMaNGOS integration, autonomous bot gameplay, performance and reliability, and preserving the Turtle WoW 1.18.1 experience. It is not a standalone server or a WoW client.

> **Important:** This README describes this fork and its custom VMaNGOS host. Documentation or quick-build examples intended for the original TortoiseWoW host must not be used interchangeably without checking the host's supported APIs and SQL migration process.

## Features

- **Autonomous living world:** Bots can quest, grind, level, travel, equip gear, use vendors and participate in the auction economy.
- **Player-controlled companions:** Invite your own account alts or interact with available mercenary bots; issue tactical commands using `.bot`.
- **Class and group combat:** Native C++ AI strategies for Vanilla's nine classes, including Turtle WoW 1.18.1 abilities, healing, tanking, crowd control and threat handling.
- **Dungeons and raids:** Group planning, pulls, line of sight, boss tactics, recovery and encounter diagnostics.
- **Battlegrounds and groups:** Bot queue services, battleground participation and dungeon group fill systems.
- **Performance engineering:** Work on bot AI allocation pressure, update pacing, lifecycle isolation, database cleanup and larger bot populations.
- **Monitoring and debugging:** Optional observability dashboard, telemetry, in-game diagnostics, structured logs and performance instrumentation.
- **Independent module architecture:** Headless bot sessions, host adapters, module-owned configuration and SQL; no client executable is needed to run bots.

Individual features may require configuration, appropriate content data or further compatibility testing. Support and performance for large bot populations depend on the host machine and server configuration; population goals are not guaranteed capacity benchmarks.

## Project structure

| Location | Role |
| --- | --- |
| [src/](src/) | Native module entry point and script registration |
| [host/](host/) | VMaNGOS host integration and adapters |
| [runtime/](runtime/) | Bot lifecycle, account/pool services and runtime systems |
| [ai/](ai/) | Playerbot AI, strategies, spell and class logic |
| [behavior/](behavior/) | Movement and player convenience behaviors |
| [commands/](commands/) | Player-facing bot commands and order handling |
| [conf/](conf/) | Module configuration template |
| [data/sql/](data/sql/) | Module SQL for world and character databases |
| [data/vmangos/](data/vmangos/) | VMaNGOS integration manifest/baseline metadata |
| [TortoiseBots.cmake](TortoiseBots.cmake) | Native module build integration |
| [CHANGELOG.md](CHANGELOG.md) | Detailed project changes |

## Build with the Ildourol core

This is the recommended host for the `vmangos-bots` branch. Use matching revisions of the core and this module when upgrading.

### 1. Clone the core and module

```bash
git clone --branch main https://github.com/Ildourol/core.git
cd core
git clone --branch vmangos-bots https://github.com/Ildourol/TortoiseBots-extended.git modules/TortoiseBots
```

The module directory **must** be named `TortoiseBots` for the expected loader and module SQL layout. Keep the module's Git history in its own repository; do not copy all of its source files into the game core.

### 2. Configure and compile

**Linux:**

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$PWD/server" -DMODULES=static -DBUILD_PLAYERBOTS=OFF
cmake --build build --parallel
cmake --install build
```

**Windows (PowerShell with Visual Studio 2022 and C++ tools):**

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DCMAKE_INSTALL_PREFIX="$PWD/server" -DMODULES=static -DBUILD_PLAYERBOTS=OFF
cmake --build build --config Release --parallel
cmake --install build --config Release
```

Builds require the core's normal dependencies and compatible MariaDB database access. A compatible runtime client-data set is needed to start the game server. The examples enable native static module linkage. Review the CMake output to confirm that `TortoiseBots` is discovered and enabled before building.

**Do not enable `BUILD_PLAYERBOTS=ON` together with TortoiseBots.** That option enables the legacy VMaNGOS PlayerBots implementation, whose bot command system conflicts with this module. The VMaNGOS core also rejects dynamic module linkage on Windows; use `MODULES=static` there.

### 3. Prepare configuration

The module supplies two configuration files:

| Config | Purpose |
| --- | --- |
| `aiplayerbot.conf` | Main playerbot behavior, AI tuning and observability |
| `modules/tortoise_bots.conf` | Native module services, host adapter controls and diagnostics |

The CMake installer uses the templates in [ai/playerbot/aiplayerbot.conf.dist.in](ai/playerbot/aiplayerbot.conf.dist.in) and [conf/tortoise_bots.conf.dist](conf/tortoise_bots.conf.dist), creating active configurations on first install without overwriting existing admin settings. Review their actual installed locations relative to the core's chosen configuration directory. Preserve custom values when upgrading; compare new template keys with the code defaults.

For a core-only run with the module compiled but inactive, `AiPlayerbot.Enabled = 0` is available in `aiplayerbot.conf`.

### 4. Set up MariaDB and module SQL

The host uses **MariaDB** for its persistent databases. This module has its own migrations in [data/sql/world/](data/sql/world/) and [data/sql/character/](data/sql/character/).

- Initialize the core databases and the Turtle world snapshot using the [core README](https://github.com/Ildourol/core#database-setup-mariadb).
- Verify the existing database migration records, then stage/apply **only pending module migrations** using the migration procedure implemented by the particular core revision.
- Preserve the module's migration history, including any `characters.module_migrations` records used by your integration. Do not blindly replay SQL already represented in a snapshot or previously applied.
- Take MariaDB backups before changing existing accounts, characters or world data, and verify SQL in a disposable test instance.

**Do not assume** the original TortoiseWoW host's module auto-updater is identical to the VMaNGOS port. Confirm the effective SQL folders, updater settings and migration registration in the running host before relying on startup to apply module data.

### 5. Start and verify

Start `realmd` and `mangosd` using the active core configuration. Check world-server startup logs for TortoiseBots registration, loaded module configuration, bot initialization, migration errors and missing maps/vmaps/mmaps. Test first with a small bot population and basic commands before increasing the configured pool.

## Using the bots

Start with `.bot help` in-game, then consult the command and gameplay documentation for managing account alts, hired companions, group orders, travel and dungeon tactics. Available commands depend on the installed module revision and permissions.

The optional [TortoiseBotsManager](https://gitlab.com/tortoisebots/TortoiseBotsManager) addon offers an in-game `/tbm` interface. An addon improves control and visibility, but the AI itself operates server-side without a connected client.

## Observability and performance

The module includes observability telemetry and integration for a separate dashboard executable. Default configuration declares `AiPlayerbot.Observability = 1`, dashboard autostart, telemetry port `9195` and HTTP port `8095`. The dashboard binary must be present for browser visualization; the CMake integration may download a checksum-verified upstream release when enabled and network access is available.

Review dashboard settings before exposing any telemetry or HTTP port to a network. Keep development dashboards on localhost unless you explicitly configure access controls. Configure a small initial bot population, measure server tick time and memory, then tune AI pacing and login limits for your hardware.

## Documentation and development

This fork originates from TortoiseBots, which maintains comprehensive player and developer references. Relevant guides include:

| Resource | Description |
| --- | --- |
| [Original TortoiseBots documentation](https://gitlab.com/tortoisebots/TortoiseBots) | Upstream project, release information and documentation |
| [CHANGELOG.md](CHANGELOG.md) | Changes in this repository |
| [CONTRIBUTING.md](CONTRIBUTING.md) | Contribution requirements |
| [NOTICE.md](NOTICE.md) | Attribution and licensing conditions |
| [TortoiseBots.cmake](TortoiseBots.cmake) | Authoritative source selection, build and installation integration |
| [Core repository](https://github.com/Ildourol/core) | Compatible VMaNGOS-based host |

Report bugs with the **core commit, module commit, MariaDB migration state, bot configuration and reproduction steps**. Keep host-specific integrations in the adapter layer where practical, and test combat, bot lifecycle, dungeon logic and database upgrade paths after nontrivial changes.

For local engineering work, maintain private workspace plans, migration indexes and agent playbooks separately from the module's required C++ sources, CMake files, configuration and SQL payloads.

## Credits and licensing

**TortoiseBots is originally developed by Sagiroth.** This fork builds on upstream work and contributions from its wider community.

> Playerbots: TortoiseBots by Sagiroth — https://gitlab.com/tortoisebots/TortoiseBots

Preserve upstream source attribution and required in-game notices in modified builds. Original TortoiseBots work is offered under **AGPL-3.0-or-later OR GPL-2.0-or-later**, while certain donor-derived contributions are AGPL-only. **Do not assume every file is dual-licensed.** Read [NOTICE.md](NOTICE.md), [LICENSE](LICENSE), [LICENSE-GPL-2.0](LICENSE-GPL-2.0), and source-level headers before distributing combined builds.

This is an independent, community-developed project, not affiliated with Blizzard Entertainment or the official Turtle WoW service.
