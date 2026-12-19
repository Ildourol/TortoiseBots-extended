[![Latest release](https://img.shields.io/gitlab/v/release/tortoisebots/TortoiseBots?label=release&logo=gitlab)](https://gitlab.com/tortoisebots/TortoiseBots/-/releases/permalink/latest)
[![Support on Ko-fi](https://img.shields.io/badge/Ko--fi-support-FF5E5B?logo=ko-fi&logoColor=white)](https://ko-fi.com/sagiroth)
[![Discord](https://img.shields.io/badge/Discord-join-5865F2?logo=discord&logoColor=white)](https://discord.gg/A2QeKRtHcb)

# TortoiseBots

> **About this fork (`Ildourol/TortoiseBots-extended`):** An extended VMaNGOS-compatible fork of Sagiroth's `TortoiseBots` module, tuned for 1,000+ autonomous bots, zero-allocation AI passes, and isolated static linking alongside `mod-twow-*` modules.

An independent, native PlayerBots module for **Tortoise WoW 1.18.1** ([`tortoise-wow`](https://github.com/tortoise-wow/tortoise-wow), `main` branch). Bot AI, combat strategies, and lifecycle management live entirely inside this module as decoupled C++ headless sessions with no game client; the core compiles and runs cleanly without it.

> **Local fork (`Ildourol/TortoiseBots-extended`, `vmangos-bots` branch):** the active host is the custom Turtle 1.18.1 VMaNGOS core `Ildourol/core`. The upstream quick-build below targets the original Tortoise host; for local VMaNGOS setup, the build matrix, migration staging and snapshot rules, follow [`docs/developers/vmangos-port.md`](docs/developers/vmangos-port.md) and [`AGENTS.md`](AGENTS.md).

> [!TIP]
> **New here? Start with [Getting Started](docs/play/getting-started.md)** — client setup, [TortoiseBotsManager](https://gitlab.com/tortoisebots/TortoiseBotsManager) (`/tbm`), bringing alts into your party, and the [feature table](docs/play/features.md).

## Highlights

- **Living world & earned progression:** Autonomous pool bots level, quest, grind, travel by foot/flight/boat, and trade on the Auction House with their own loot and gold.
- **Player control first:** Adventure with account alts or hired mercenaries; explicit `.bot` orders always override automation.
- **Combat, dungeons & PvP:** Nine-class rotations with Turtle 1.18.1 custom abilities, LoS pullback pulls, CC discipline, wipe recovery, LFT backfill, and WSG/AB/AV matchmaking.
- **Observability:** Live 2D browser map, Prometheus metrics, structured CSV logs, and in-game `/tbm` panel.

## Quick Build (original Turtle host / upstream)

Inside your `tortoise-wow` (`main` branch) checkout (for the local VMaNGOS host
use the commands in [`docs/developers/vmangos-port.md`](docs/developers/vmangos-port.md)):

```bash
git clone https://gitlab.com/tortoisebots/TortoiseBots.git modules/TortoiseBots
cmake -B build -DMODULES=static -DMODULE_TORTOISEBOTS=static
cmake --build build -j"$(nproc)"
```

Install copies `aiplayerbot.conf.dist` next to `mangosd.conf` and creates `aiplayerbot.conf` and `modules/tortoise_bots.conf` on first install only. On the original Turtle host, module SQL in `data/sql/world` and `data/sql/character` is applied automatically on startup when its updater is enabled. On the active VMaNGOS host, the module runner skips `TortoiseBots`, so follow the staging and `characters.module_migrations` procedure in [`docs/developers/vmangos-port.md`](docs/developers/vmangos-port.md).

## Documentation

| Guide / Reference | Description |
|---|---|
| **[Getting Started](docs/play/getting-started.md)** | Client setup, `/tbm` addon, summoning alts, and first party setup |
| [What Bots Can Do](docs/play/features.md) | Feature catalog, defaults, and configuration toggle flags |
| [Documentation Start Page](docs/README.md) | Central switchboard, quick task finder, and audience directory |
| [Player Commands](docs/play/commands/README.md) | `.bot` command reference, whisper syntax, and tactical intents |
| [Class AI & Rotations](docs/classes/overview.md) | Rotations, specs, and Turtle WoW 1.18.1 custom abilities |
| [Dungeon & Raid Tactics](docs/play/dungeons-and-raids.md) | Line-of-sight pullback pulls, CC discipline, and wipe recovery |
| [Living World & Economy](docs/world/living-world.md) | Autonomous roaming, questing, vendor trips, and gear |
| [Configuration & Tuning](docs/server/configuration.md) | Settings reference, presets, and configuration files |
| [Observability Dashboard](docs/server/dashboard.md) | Real-time web dashboard, 2D live map, and Prometheus metrics |
| [Architecture Invariants](docs/developers/architecture.md) | Decoupled C++ rules, headless sessions, and host boundary seams |

## Credit & Support

TortoiseBots is made by **Sagiroth**. Forks, repacks, Docker bundles, videos, and public servers are welcome — please credit it:

```text
Playerbots: TortoiseBots by Sagiroth — https://gitlab.com/tortoisebots/TortoiseBots
```

Keep the in-game attribution line (`by Sagiroth`, source URL, licence) visible in modified builds (see [`NOTICE.md`](NOTICE.md#attribution-author-notice)). Optional support: [**Ko-fi**](https://ko-fi.com/sagiroth).

## Licence

Dual-licensed under **AGPL-3.0-or-later** ([`LICENSE`](LICENSE)) or **GPL-2.0-or-later** ([`LICENSE-GPL-2.0`](LICENSE-GPL-2.0)); a few donor-derived files stay AGPL-only. See [`NOTICE.md`](NOTICE.md) and [`docs/developers/licensing-audit.md`](docs/developers/licensing-audit.md).

Non-commercial community project made for educational purposes. Donations only support development and buy no access or service. Not affiliated with Turtle WoW or Blizzard Entertainment.

---

## Current Continuation & Active Work

This fork (`Ildourol/TortoiseBots-extended`, `vmangos-bots` branch) continues VMaNGOS integration and reliability work on top of `TortoiseBots`. Current efforts focus on serializing bot database cleanup (`PlayerbotFactory`), tuning default startup bot pacing (`1,000–1,200` bots at 10 logins/sec), stabilizing combat/movement/BG tactics, and maintaining clean isolated static builds; continuous plans, audits, and history are tracked in [`docs/PLANS.md`](docs/PLANS.md), [`docs/AUDITS.md`](docs/AUDITS.md), and [`docs/CHANGELOG_HISTORY.md`](docs/CHANGELOG_HISTORY.md).
