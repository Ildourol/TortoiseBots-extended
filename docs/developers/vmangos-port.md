---
id: vmangos-port
title: Turtle VMaNGOS port and verification
category: developers
summary: Maintain and verify TortoiseBots against the custom Turtle VMaNGOS core and its converted world snapshot.
tags: [vmangos, port, migration, verification]
relates_to: [vmangos-port-issue, developers-host-api]
---

# Turtle VMaNGOS port and verification

The [port issue](vmangos-port-issue.md) defines acceptance. The [baseline profile](../../data/vmangos/baseline.json) records the source revisions and SQL fingerprints used for this port; the per-file immutable baseline manifest is [data/vmangos/manifest.json](../../data/vmangos/manifest.json). Keep the references read-only.

## Host roles (never conflate "core")

| Checkout | Role | Use it for |
|---|---|---|
| `C:\Users\Admin\AntigravityProfiles\Projects Twow\Turtle wow core\core` (`Ildourol/core`, `main`) | **Active VMaNGOS host** | The custom Turtle VMaNGOS target. Its declarations, runtime call sites, schema, transport/lifecycle and converted world data govern implementation and SQL for this port. Read-only for module tasks; never edit from this repository. Observed in this workspace: HEAD `2ae2161153a7` (dirty with unrelated uncommitted docs/tooling), ahead of `target_core_baseline` `f75436b16` and 74 changed core `sql/migrations` files since that baseline; `tools/migration_index` is uncommitted/untracked there. Report drift; never treat latest HEAD as tested compatibility. |
| `tortoise-wow-original-dev` (`tortoise-wow/tortoise-wow`, branch `1181dev`, `a4972d9a`; observed with untracked `issues/`) | **Original Turtle host** (read-only) | Original Turtle 1.18.1 behavior, custom-content reference flag, and supported compatibility target for shared host paths. AGPL-3.0. **NEVER edit.** Its `src/game/SessionTransport.h`, `HeadlessSessionMgr.h`, `WorldSession.h` live directly under `src/game/` and it has `IsCharacterLocked`; it is the layout `verify_penqle_host_contract.sh --host original` checks. |
| `TortoiseBots-original-dev` (`gitlab.com/tortoisebots/TortoiseBots`, `1fa226756`) | **Original module** (read-only) | Established module behavior, commands, original install SQL (reference only — do not replay blindly on VMaNGOS). Extended started from this commit. |
| `vmangos-original-dev`, `vmangos-ileboi-playerbots`, `TortoiseBots-Thorsten42-vmangos`, `comfycraft-source-main`, other donor checkouts | Read-only references/donors | Evidence only; never write or vendor. |
| `../tortoise-docker`, `../tortoise-wow` | Not verified checkouts in this workspace | Do not assume their scripts/mounts/paths exist; `scripts/sync-to-docker.sh` is optional-only. Never restart or build against an unverified target. |

Original module SQL is reference only on VMaNGOS. The active host's `[ModuleSQL]` runner (`Database.AutoUpdate.Enabled`, default off) explicitly **skips `TortoiseBots`**; module character migrations are staged outside both checkouts and registered in `characters.module_migrations`. Do not replay original module `data/sql/world` SQL on the snapshot.

## Bring forward a donor change

1. Record the donor repository, pinned SHA and the target host/core revision/subject. Inspect the donor change and its callers (`git show`) and donor history/follow-ups for reverts or temporary hacks. Confirm the target still provides the corresponding host behavior and that target data (original Turtle 1.18.1 for custom content; active core schema/DBC/DB) contains the spells/talents/items/mechanics.
2. Bring the behavior into the feature branch (reimplement; never vendor architecture or expand coupling). Put host-specific adaptations in the module's `host/` boundary, build integration or compatibility shim. The VMaNGOS host uses typed packets via `host/BotOpcode.h::HandleBotOpcode`/`AcknowledgeBotWorldport`; never pass raw `WorldPacket` to a typed handler or hand-edit generated handlers. Keep bot-generated actions synchronous when the caller reads the resulting state in the same tick.
3. If the change reaches SQL, compare affected tables and records with the converted Turtle world snapshot; use `runtime/CoreSqlColumns.h` (`TB_COL_*`) for host-varying core columns; keep module SQL free of `DELIMITER` and `/*!...*/`; never edit an applied migration (forward-only). Check the migration on a fresh disposable MariaDB schema and again on a copy of existing test data if it modifies player state (future approved task; never in governance/audit work). Review changed or added drafts before updating metadata; baseline/snapshot regeneration requires explicit approval.
4. Run checks for the changed boundary and record source revision, exact command/exit and evidence. Keep compile, link, SQL import, startup and in-game results distinct.

## Configure a test build (matrix; verify actual options first)

Expose Extended as `modules/TortoiseBots` in a test checkout of the target core (junction exists in the active core checkout). Keep `TortoiseBots.cmake` and the module loader's expected directory name. Put **all** local Windows test builds and staging under `C:\Users\Admin\AntigravityProfiles\Projects Twow\vmangos-test-builds\agent-builds\<task>` and `...\staging-<task>` per concurrent worker/task; never inside this repository, `core`, module folders or live `Server\`. Existing shared directories are single-owner.

Run the read-only preflight and policy check from Extended first:

```text
python tools/verify_migration_policy.py --core <active-core-checkout>
python tools/prepare_vmangos_migrations.py --core <active-core-checkout>
python -B -m unittest discover -s tools -p "test_vmangos_port.py"
```

Build matrix (active VMaNGOS host; core declares C++14, module target requests C++17 per target only):

```text
# TortoiseBots static only (bot-free legacy; generator/platform per build-server.bat)
cmake -S <core-checkout> -B "C:/Users/Admin/AntigravityProfiles/Projects Twow/vmangos-test-builds/agent-builds/<task>-tb" -G "Visual Studio 17 2022" -A x64 -DMODULES=disabled -DMODULE_TORTOISEBOTS=static -DBUILD_PLAYERBOTS=OFF -DTORTOISEBOTS_DASHBOARD_DOWNLOAD=OFF -DENABLE_CPPTRACE=OFF
cmake --build "C:/Users/Admin/AntigravityProfiles/Projects Twow/vmangos-test-builds/agent-builds/<task>-tb" --config Release --target mangosd realmd

# Genuinely bot-free core (proves the module/core runs with no bot system)
cmake -S <core-checkout> -B "C:/Users/Admin/AntigravityProfiles/Projects Twow/vmangos-test-builds/agent-builds/<task>-botfree" -G "Visual Studio 17 2022" -A x64 -DMODULES=disabled -DBUILD_PLAYERBOTS=OFF
cmake --build "...agent-builds/<task>-botfree" --config Release --target mangosd realmd

# All module linkage (when shared interfaces change)
cmake -S <core-checkout> -B "...agent-builds/<task>-allmodules" -G "Visual Studio 17 2022" -A x64 -DMODULES=static -DMODULE_TORTOISEBOTS=static -DBUILD_PLAYERBOTS=OFF -DTORTOISEBOTS_DASHBOARD_DOWNLOAD=OFF

# Legacy PlayerBots compatibility test only (NOT bot-free proof)
cmake -S <core-checkout> -B "...agent-builds/<task>-legacy" -G "Visual Studio 17 2022" -A x64 -DMODULES=disabled -DMODULE_TORTOISEBOTS=disabled -DBUILD_PLAYERBOTS=ON
```

- `BUILD_PLAYERBOTS=ON` combined with TortoiseBots enabled is rejected at configure by `modules/CMakeLists.txt` (legacy `.bot` command table collides); never combine them. Keep `RandomBot.Enable`, `BattleBot.AutoJoin` and `AHBot.Enable` off if testing with `BUILD_PLAYERBOTS=ON`. `MODULES=static` builds every module under `core/modules` (17 static modules observed in the shared build); use `-DMODULES=disabled` (or `-DMODULE_TORTOISEBOTS=static`) for TortoiseBots-only. CMake cache values persist; use a fresh per-task directory and record `MODULES`, `MODULE_TORTOISEBOTS`, `BUILD_PLAYERBOTS`, `TORTOISEBOTS_DASHBOARD_DOWNLOAD`, `ENABLE_CPPTRACE` and configured loader module count. `TORTOISEBOTS_DASHBOARD_DOWNLOAD` defaults ON and downloads a dashboard during configure; pass `OFF` for local/isolated builds.
- On VMaNGOS, auction eligibility currently uses the core's loaded data without the original host's separate Turtle content-phase filter. Validate auction behavior independently before enabling module AhBot. The live repack runtime is `...\Turtle wow server vmangos` (single owner; ports 3306/3724/8090/8088) and its `build-server.bat` configures the shared `build-tortoisebots` directory and deploys into live `Server\bin`/`Server\etc` — never invoke it or reconfigure the shared tree without exclusive assignment/explicit approval. Its `start-server.bat` auto-applies pending core migrations and writes backups before boot.

## Stage and validate the databases

Start with the exact converted world snapshot named in the profile (SHA-256 `a86ee3...`) and apply the target core's pending migrations using its own procedure. The snapshot already contains the converted recruiter NPCs (`95000-95067`), hire quests (`90100`-series), module world data and `tortoise_mercenary_hire`; the two module world tables absent from the snapshot (`ai_playerbot_rpg_races`, `ai_playerbot_texts_chance`) were removed by later original migrations. The original module world SQL (`data/sql/world/20260928100000_world.sql`) deletes existing recruiters and then fails inserting original-schema columns; never replay original module world SQL. Post-snapshot module world files (for example `data/sql/world/20261215230000_world.sql` adding `rgddps` rows) are fingerprinted but are **not** present in the snapshot and are not staged by the current preflight; they require a separate reviewed world staging/rebuild path before assuming their effects exist.

Native host contracts differ (see `AGENTS.md` for both):
- **Active VMaNGOS host:** core `sql/migrations/*.sql` direct children compiled into `migrations_list.h` (ID-only `migrations(id)`, statement autocommit, missing IDs fail startup, extra only warn; core runner supports `DELIMITER` but module scanner does not); module scanner records filename-only `module_migrations(module, filename, applied_at)` after all statements succeed and explicitly skips `TortoiseBots`; partial failures leave earlier statements applied with no row. Never rely on multi-statement transactions; core `migrations` table DDL is `MyISAM`.
- **Original Turtle host (reference):** `AutoUpdater` hashes content (SHA-1) into `migrations(Id, Name, Module, Hash, AppliedAt)`; template `SortByName=1`; transaction-wrapped (DDL implicitly commits); no `DELIMITER`; aborts startup on failure; original template/code config fallback differences mean deleting lines can silently change behavior. Changed content re-running is original-host behavior, never permission to edit an applied migration.

For a VMaNGOS realm that has never installed TortoiseBots, stage the audited character migrations outside both source checkouts (explicitly authorized staging task only; never in audit/governance work):

```text
python tools/prepare_vmangos_migrations.py --core <core-checkout> --output "C:/Users/Admin/AntigravityProfiles/Projects Twow/vmangos-test-builds/staging-<task>"
```

Staging copies selected migrations as `<id>_characters.sql` without executing SQL and writes `register_module_migrations.sql`. It rejects changed/removed/renamed inputs, unapproved new drafts, changes to the skip set, invalid names and existing migration IDs in the target checkout. Review staged files, **apply them in filename order, verify affected rows/tables, then** run `register_module_migrations.sql` to record them in `characters.module_migrations` (`module = 'TortoiseBots'`, `filename = '<id>_char.sql'`) rather than `characters.migrations`. Registration SQL is insert-only by default; passing `--cleanup-legacy-migrations` additionally emits a reviewed `DELETE FROM migrations WHERE id IN (...)` for previously misplaced rows. The tool does **not** create a backup; the operator must take and verify a backup before running any emitted cleanup (legacy cleanup is a separate explicitly approved procedure, never routine agent behavior and never run during policy/audit tasks). Recording module IDs in `characters.migrations` causes core's `Database::CheckRequiredMigrations` to log `WARNING! Database 'characters' has the following extra migrations:` because those IDs are not part of core's `migrations_list.h`. Registration alone is not proof of application. The legacy Turtle updater cleanup and historical player data repairs are excluded. For an existing original-host realm, migrate core-owned characters and accounts through a separately verified conversion first.

Preserve character/account ownership, GUID mapping, bot inventory, hire state, guild/auction state and persistent data. Module-owned tables such as `tortoise_bots_hire` (which authorizes deletion of created characters, revalidating `character_guid`, `character_account_id`, `owner_account_id`), `tortoise_bots_pool_account`, `tortoise_bots_owned_character`, `tortoise_bots_claimed`, `tortoise_bots_ahbot_seller` (and related `tortoise_bots_*` tables) are raw GUID/account-keyed registries: transfer module-owned data only after validating every account and character GUID still identifies the same owner, never raw-copy hire/ownership rows, and use approved backups. Rebuild only proven disposable/regenerable caches. No persistent DB reset, ledger repair, import, startup migration, snapshot edit/re-fingerprint or baseline regeneration in governance/audit tasks. Future tests use disposable MariaDB schemas and sanitized copies covering fresh, upgrade, injected-failure retry, effective state and ledger assertions without assuming DDL rollback.

## Read-only index contract and governance tooling

- Active core's `tools/migration_index` (if present; currently uncommitted/untracked there) is read-only audit metadata, not a competing ledger. Active corpus is direct `sql/migrations` children only; never inspect/list/open/parse/execute `sql/old_migrations` or archives. Run `python -B tools/migration_index/mi.py check` before relying on it; never hand-edit generated artifacts; fixture apply only in disposable fixture repos; real maintenance requires fail-closed eligibility, disposable MariaDB evidence and the owner's exact plan-digest approval; never run runtime SQL against real DBs for index work. Do not create a duplicate full index in Extended.
- Extended's `tools/verify_migration_policy.py` and `data/vmangos/manifest.json` are a **minimal read-only snapshot/manifest comparison**: unchanged/changed/removed/renamed detection for the 359 baseline files, naming/duplicate-ID/forbidden-construct/skip-set checks, aggregate baseline and snapshot SHA checks, core revision drift reporting and optional cross-stream overlap report. A manifest proves only that files were not modified since the snapshot, not historical immutability and never that a realm applied them; added files are drafts, never verified applied. Report cross-repository SQL overlaps without automatic deletion or correction.

## Verify the realm (future approved runtime task only; not for policy/docs work)

Start a disposable test realm with the configured module and Turtle 1.18.1 client build 7272. Begin with `AiPlayerbot.Enabled = 1` and `AiPlayerbot.RandomBotAutologin = 0` for a controlled owned-alt test. The live repack is single-owner; never deploy/restart/mutate it without explicit approval.

1. Confirm the startup log identifies Extended and the target core, and shows no migration, missing table or session errors.
2. Use `.bot add <alt>`, then invite the bot, issue follow and combat orders, and confirm the TBM command path receives a reply.
3. Dismiss the alt, add it again, and log into it from the real client. Confirm that reclaim removes the bot session and does not disconnect the account.
4. Repeat dismissal and verify saved state and clean shutdown. Test queue offers, collection mounts, guild bank delivery and auction accounts separately before enabling those features.
