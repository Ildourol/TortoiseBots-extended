---
id: vmangos-port
title: Turtle VMaNGOS port and verification
category: developers
summary: Maintain and verify TortoiseBots against the custom Turtle VMaNGOS core and its converted world snapshot.
tags: [vmangos, port, migration, verification]
relates_to: [vmangos-port-issue, developers-host-api]
---

# Turtle VMaNGOS port and verification

The [port issue](vmangos-port-issue.md) defines acceptance. The
[baseline profile](../../data/vmangos/baseline.json) records the source revisions
and SQL fingerprints used for this port. Keep the references read-only.

| Checkout | Use it for |
|---|---|
| `TortoiseBots-original-dev` | Original module behavior, install SQL and future module updates. This checkout and Extended started at the same commit, `1fa226756`. |
| `tortoise-wow-original-dev` | Original Turtle host behavior and the existing module's compatibility baseline. |
| `core` | The custom Turtle VMaNGOS target. Its declarations, runtime call sites and converted world data govern this port. |
| Archived `Turtle wow` | Historical bot behavior and verification examples. The archived bot subsystem managed sessions itself. This module uses the active core's headless lifetime and script callbacks. |

## Bring forward a donor change

1. Record the original commit and the target core commit subject. Inspect the
   donor change and its callers with `git show`. Confirm that the target still
   provides the corresponding host behavior.
2. Bring the behavior into the feature branch. Put host-specific adaptations in
   the module's `host/` boundary, build integration or compatibility shim. The
   VMaNGOS host uses typed packets. Keep bot-generated actions synchronous when
   the caller reads the resulting state in the same tick.
3. If the change reaches SQL, compare the affected tables and records with the
   converted Turtle world. Check the same migration on a fresh disposable
   schema and again on a copy of existing test data if it modifies player state.
   Review changed or added migrations before updating the profile fingerprints.
4. Run checks for the changed boundary and record source revision, exact
   command and evidence. Keep compile, link, SQL import, startup and in-game
   results distinct.

## Configure a test build

Expose Extended as `modules/TortoiseBots` in a test checkout of the target
core. Keep `TortoiseBots.cmake` and the module loader's expected directory name.
Run the preflight from Extended, with the path to the target checkout.

```text
python tools/prepare_vmangos_migrations.py --core <core-checkout>
python -B -m unittest discover -s tools -p test_vmangos_port.py
cmake -S <core-checkout> -B "C:/Users/Admin/AntigravityProfiles/Projects Twow/vmangos-test-builds/build-tortoisebots" -DMODULE_TORTOISEBOTS=static -DBUILD_PLAYERBOTS=OFF -DTORTOISEBOTS_DASHBOARD_DOWNLOAD=OFF
cmake --build "C:/Users/Admin/AntigravityProfiles/Projects Twow/vmangos-test-builds/build-tortoisebots" --config Release --target mangosd
cmake -S <core-checkout> -B "C:/Users/Admin/AntigravityProfiles/Projects Twow/vmangos-test-builds/build-core-only" -DMODULE_TORTOISEBOTS=disabled -DBUILD_PLAYERBOTS=ON
cmake --build "C:/Users/Admin/AntigravityProfiles/Projects Twow/vmangos-test-builds/build-core-only" --config Release --target mangosd
```

The module requests C++17 for its target. Pass `-DBUILD_PLAYERBOTS=OFF` when
building with `TortoiseBots-extended` to isolate the core's legacy PlayerBots
(keep `RandomBot.Enable`, `BattleBot.AutoJoin`, and `AHBot.Enable` off if
testing with `BUILD_PLAYERBOTS=ON`). Keep all local test builds and test
staging under `C:/Users/Admin/AntigravityProfiles/Projects Twow/vmangos-test-builds`.
On VMaNGOS, auction eligibility currently uses the core's loaded data without
the original host's separate Turtle content-phase filter. Validate auction
behavior independently before enabling module AhBot.

## Stage and validate the databases

Start with the exact converted world snapshot named in the profile and apply
the target core's pending migrations using its own procedure. The snapshot
already contains the converted recruiter NPCs, hire quests, and module world
data. The two module world tables absent from the snapshot were removed by
later original migrations. The original world SQL can delete the existing
recruiters and then fail when inserting columns from the original schema.

For a VMaNGOS realm that has never installed TortoiseBots, stage the audited
character migrations outside both source checkouts:

```text
python tools/prepare_vmangos_migrations.py --core <core-checkout> --output "C:/Users/Admin/AntigravityProfiles/Projects Twow/vmangos-test-builds/staging-char-migrations"
```

Staging copies the selected migrations as `*_characters.sql` without executing
SQL, and also writes `register_module_migrations.sql`. It rejects changed
inputs and existing migration IDs in the target checkout. Review the staged
files, apply them in filename order, and run `register_module_migrations.sql`
to record them in `characters.module_migrations` (`module = 'TortoiseBots'`,
`filename = '<id>_char.sql'`) rather than `characters.migrations`. Recording
them in `characters.migrations` causes core's `Database::CheckRequiredMigrations`
to log `WARNING! Database 'characters' has the following extra migrations:`
because those IDs are not part of core's `migrations_list.h`. On an existing
realm that already inserted them into `characters.migrations`,
`register_module_migrations.sql` migrates those ledger rows over to
`module_migrations` and removes the extra rows from `migrations`. Confirm the
ledger and affected tables. The legacy Turtle updater cleanup and historical
player data repairs are excluded. For an existing original-host realm, migrate
core-owned characters and accounts through a separately verified conversion
first.
Transfer module-owned data only after validating that every account and
character GUID still identifies the same owner. Rebuild regenerable caches.

## Verify the realm

Start a disposable test realm with the configured module and Turtle 1.18.1
client build 7272. Begin with `AiPlayerbot.Enabled = 1` and
`AiPlayerbot.RandomBotAutologin = 0` for a controlled owned-alt test.

1. Confirm the startup log identifies Extended and the target core, and shows
   no migration, missing table or session errors.
2. Use `.bot add <alt>`, then invite the bot, issue follow and combat orders,
   and confirm the TBM command path receives a reply.
3. Dismiss the alt, add it again, and log into it from the real client. Confirm
   that reclaim removes the bot session and does not disconnect the account.
4. Repeat dismissal and verify saved state and clean shutdown. Test queue
   offers, collection mounts, guild bank delivery and auction accounts
   separately before enabling those features.
