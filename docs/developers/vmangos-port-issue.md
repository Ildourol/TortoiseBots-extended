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
commands. The original Turtle host remains a supported target. This port
uses the native module loader and the core's headless sessions.

The VMaNGOS module build must be opt-in. The realm must be able to start
without TortoiseBots. Existing world content and character ownership are
preserved during migration. The port does not transfer player accounts or
whole character databases between cores.

Acceptance requires builds with the module enabled and disabled, the shipped Turtle world with
the target migrations, and a disposable realm test covering add, movement,
dismiss and normal client login to the released character. A maintainer can
use this local issue as the feature contract before opening a PR.
