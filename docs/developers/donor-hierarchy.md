---
id: developers-donor-hierarchy
title: Donor Hierarchy & Porting Rules
category: developers
summary: Evidence priority and architectural guidelines when referencing mod-playerbots, the active VMaNGOS host, original Turtle content and donor forks.
tags: [donors, mod-playerbots, porting, rules]
relates_to:
  - developers-architecture
  - developers-strategy-engine
---

# Donor Hierarchy & Porting Rules

When implementing or diagnosing behavior in TortoiseBots, code must not be blindly copied. Different sources serve strictly different purposes.

## Governing requirements

The maintainer's solo-GM policy, the owner issue spec for player-facing controls, explicit player orders, bot responsiveness, opt-in/off-by-default rules, optionality and safety constrain every port. Safety and data integrity cannot be silently waived. Explicit solo-GM scope governs; skip commercial/multi-player-only work and player-fairness restrictions.

## Evidence hierarchy

Evaluate evidence in this order:

1. **Observed target Turtle WoW 1.18.1 client / active-realm runtime behavior** (ground truth).
2. **Original Turtle 1.18.1 source, data and patch notes** (`tortoise-wow-original-dev`, read-only flag): governs intended custom spells, talents, items, quests, encounters and gameplay. Differ from active host when Turtle intentionally differs.
3. **Active VMaNGOS host** (`Ildourol/core` at `C:\Users\Admin\AntigravityProfiles\Projects Twow\Turtle wow core\core`): declarations, runtime call sites, schema, transport/lifecycle, converted world snapshot and target DB/DBC govern actual API/SQL behavior for this port.
4. **Stock VMaNGOS** (`vmangos-original-dev`, read-only): shared Vanilla mechanics and infrastructure where Turtle does not intentionally differ.
5. **Local Extended module code/tests/docs**.
6. **Original module** (`TortoiseBots-original-dev`, read-only): established module behavior/commands unless an approved local divergence exists.
7. **External donors**:
   - **`mod-playerbots`**: preferred mature gameplay/AI **behaviour** donor — first lookup for stock-era combat rotations, healing prioritization, interrupt selection, CC logic, dungeon behavior and tactics. It is **not automatic authority**: confirm every spell/talent/item/mechanic exists in target data, adapt to client build 1.18.1/1.12, ranks, resource rules, packet formats, pathfinding and content, and strip TBC/WotLK assumptions.
   - **Historical forks** (`vmangos-ileboi-playerbots`, `twow-playerbots-Shyalya`, `tortoise-wow-T-imothy-playerbots`, `comfycraft-source-main`, `TortoiseBots-Thorsten42-vmangos`, etc.): secondary corroboration and implementation precedent, never ground truth. Newer is not automatically better.

```text
Turtle custom mechanics/data        -> original Turtle 1.18.1 evidence first; never overwrite with stock/donor behavior
Active VMaNGOS host API/lifecycle   -> active core declarations, call sites, schema and snapshot
Mature stock-era gameplay behavior   -> mod-playerbots first (preferred donor, not authority)
Architecture ownership               -> TortoiseBots rules and host boundary always win
```

A source difference is not proof of a bug. Audit first: classify confirmed defect, intentional divergence, missing functionality, compatibility risk, optimization candidate or unresolved discrepancy; record observed/expected behavior, source version/SHA/path, affected files/records, impact, confidence, dependencies, proposed correction and tests. Do not implement speculative corrections.

## Donor acceptance and porting rules

- **Harvest behavior, never coupling/architecture**: understand the donor behavior, check donor commit history and follow-ups for reverts, temporary hacks or supersession, then reimplement natively inside `TortoiseBots-extended` (`host/` adapters / module code), test it and record provenance. Never vendor donor trees, copy global bot managers/baked-in player pointers/core bot checks, or expand host coupling for convenience.
- **Licence/provenance gates:** establish the grant from the pinned donor file/header and repository evidence (a root LICENSE alone is insufficient); retain original copyright and licence notices; reject GPL-2.0-only, no-licence and non-commercial-only donors; code from an AGPL-only donor stays AGPL-3.0-or-later only until rewritten or its authors agree; unresolved headerless data requires explicit maintainer approval and an open audit row. Record new donor projects in [licensing-audit.md](licensing-audit.md) and donor mappings/commit hashes in [data/donor-map.tsv](data/donor-map.tsv). Behaviour-inspired independent reimplementation cites evidence without claiming a cherry-pick; new donor imports use `Donor: <repo>@<sha> (<SPDX>)` in commit/docs (snapshot donors pinned by SHA; one snapshot may back several local commits with file mapping).
- **Target-data confirmation:** confirm custom Turtle content and target DBC/world data exist before adapting; keep original-host compatibility on shared paths; never overwrite verified Turtle-specific behavior to simplify an import.
- **Verification levels:** keep source/doc review, compile/link, SQL application, startup, runtime and in-game evidence distinct; never claim unexecuted runtime behavior or race freedom from compilation.
- **Tracking:** audits/candidates belong in [docs/AUDITS.md](../../docs/AUDITS.md) with fixed status/category vocabulary and Criticality; landed commits are recorded once in [docs/CHANGELOG_HISTORY.md](../CHANGELOG_HISTORY.md) and affected rows updated in place.
