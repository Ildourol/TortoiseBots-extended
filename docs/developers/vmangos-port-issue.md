---
id: vmangos-port-issue
title: Port TortoiseBots Extended to the Turtle VMaNGOS core
category: developers
summary: Feature contract and acceptance checks for the custom Turtle VMaNGOS port.
tags: [vmangos, port, compatibility]
relates_to: [vmangos-port]
---

# Port TortoiseBots Extended to the Turtle VMaNGOS core

The Extended module should load on the Turtle 1.18.1 VMaNGOS port and let
players add, control and dismiss their own alts with the existing bot
commands. The original Turtle host remains a supported compatibility target
for shared paths. This port uses the native module loader and the core's
headless sessions (`SessionTransport::Headless` via `HeadlessSessionMgr`).

The VMaNGOS module build must be opt-in. The realm must be able to start
without TortoiseBots and genuinely without any bot system
(`-DMODULES=disabled -DBUILD_PLAYERBOTS=OFF`); the legacy-enabled
`-DBUILD_PLAYERBOTS=ON` build is a separate compatibility test, not the
bot-free proof. Existing world content (recruiters, hire quests and module
world data) and character ownership are preserved during migration. The port
does not transfer player accounts or whole character databases between cores,
and module-owned GUID/account registries transfer only after every owner
identity mapping is validated with approved backups.

Acceptance requires builds with the module enabled, legacy-enabled and
genuinely bot-free, the shipped Turtle world with the target migrations, and a
disposable realm test covering add, movement, dismiss, reclaim and normal
client login to the released character. SQL acceptance additionally requires
disposable MariaDB fresh/upgrade/retry evidence with effective-state, ledger
(`characters.module_migrations`) and ownership assertions; source review or
registration alone is not proof. A maintainer can use this local issue as the
feature contract before opening a PR.
