# AGENTS.md

## Solo GM realm scope

This workspace serves the maintainer's private solo GM realm with TortoiseBots. Apply the [project realm policy](../../AGENTS.md) to audits and maintenance. Skip commercial and multi-player-only work, player-fairness changes, and restrictions on intentional GM or PTR features. Preserve bot responsiveness and gameplay.

**TortoiseBots** is an optional native PlayerBots module for **Tortoise WoW 1.18.1** (<https://gitlab.com/tortoisebots/TortoiseBots>). The core ([`tortoise-wow`](https://github.com/tortoise-wow/tortoise-wow) — "upstream", "core" and "core PR" mean this repo) must stay fully usable without it.

It is a hobby project built for its owner and interested players: pragmatic, small, working changes beat ceremony.

**Before you start:** every change needs an issue, only complete features go into `dev` (unfinished ones live on a feature branch), branches are named `feat/<topic>`, `fix/<topic>` or `docs/<topic>`, and the pull request description must say plainly, in player words and without code identifiers, what is added, changed and removed (see [`CONTRIBUTING.md`](CONTRIBUTING.md#pull-requests)). Read [`AGENTIC_GUIDELINES.md`](AGENTIC_GUIDELINES.md) and [`CONTRIBUTING.md`](CONTRIBUTING.md).

## Product direction

- **Gameplay/AI gold standard: mod-playerbots.** When behaviour can be better, port the modern mod-playerbots behaviour adapted to 1.12.
- **Player-facing controls follow the owner's spec** in the issue for that command; the issue text is the contract for `.bot action` and the TBM addon.
- **Player control first.** Explicit orders beat automation; a big new feature or system ships behind a toggle, off by default (fixes and smaller behaviour improvements need none).
- **Bots are always alive.** Activity throttling (`DisableActivityPriorities = 0`, `botActiveAlone`) is an opt-in kept for other forks' users, not the direction.

## Turtle VMaNGOS port

Use the [port guide](docs/developers/vmangos-port.md) and its
[feature contract](docs/developers/vmangos-port-issue.md) for the custom VMaNGOS
host. Compare `TortoiseBots-original-dev` for module behavior, the original
Turtle core for host behavior, and the active VMaNGOS core for implementation
and SQL. Treat reference checkouts (`tortoise-wow-original-dev`, `TortoiseBots-original-dev`, `vmangos-ileboi-playerbots`) as read-only. **NEVER edit `C:\Users\Admin\AntigravityProfiles\Projects Twow\Turtle wow core\tortoise-wow-original-dev`** — it serves as the read-only flag for Turtle WoW custom content (spells, talents, items, encounters, etc.) that must not be altered or overwritten; only shared/stock systems present in both may be altered or fixed. Keep changes to host
differences local to adapters where possible, and verify both host layouts
when editing a shared path.

Preserve the converted Turtle world. Review changed SQL against the target
snapshot and use the read-only migration preflight before staging character
SQL. Record source, compile, link, DB and in-game evidence separately.

## Docs (OKF) — read and keep in sync

`docs/` is the source of truth for architecture, commands, configuration, classes and mechanics; start at [`docs/README.md`](docs/README.md) / [`docs/manifest.yaml`](docs/manifest.yaml). The code is the truth when they disagree — fix the doc.

| When you change | Update | Gate |
| :--- | :--- | :--- |
| Commands / actions (`commands/*`, `actions/*`) | [`docs/play/commands/README.md`](docs/play/commands/README.md) | `python3 tools/verify_okf.py` |
| Config (`PlayerbotAIConfig.*`, `aiplayerbot.conf.dist.in`, `conf/tortoise_bots.conf.dist`) | [`docs/server/configuration.md`](docs/server/configuration.md) | `python3 tools/verify_okf.py` |
| Class AI (`strategy/<class>/*`) | the class doc in [`docs/classes/`](docs/classes/) | `python3 tools/verify_okf.py` |
| Host seams, sessions, lifecycle (`host/*`, `runtime/BotManager.*`) | [`docs/developers/host-api.md`](docs/developers/host-api.md), [`docs/developers/architecture.md`](docs/developers/architecture.md) | `tools/verify_penqle_host_contract.sh` |
| Ported donor behaviour | source repo + SHA in the PR description; a new donor project in [`docs/developers/licensing-audit.md`](docs/developers/licensing-audit.md) | — |
| Doc structure | `docs/manifest.yaml`, `docs/README.md` | `python3 tools/verify_okf.py` |
| Observability daemon (`tools/observability`, `runtime/ObservabilityEmitter.*`) | [`tools/observability/README.md`](tools/observability/README.md) | see that file |

## Reading large files

Some files are too big to read whole. Search them first and read only the part you need (`grep -n` for a heading, then `offset`/`limit`):

- `docs/reference/hire-gear.md` (generated, about 360 KB) and `docs/play/dungeon-run-leader.md` (about 260 KB).
- `docs/developers/data/capabilities.tsv` (about 48 KB) is a data table: query it, do not read it as prose.

## Architecture invariants

Full rules and rationale: [`docs/developers/architecture.md`](docs/developers/architecture.md). The ones you will hit:

- The core builds and runs with the module off (`MODULE_TORTOISEBOTS` selects it natively; `BUILD_PLAYERBOTS=OFF`).
- Core code never knows a `Player` is a bot: no `WorldSession::GetBot()`/`m_bot`/`sPlayerBotMgr`, no `if (IsBot())` in core systems. Bot sessions are generic headless transport (`SessionTransport::Headless` via `HeadlessSessionMgr`), never `!GetSocket()`; keep logon-yield/GUID-preemption protections intact.
- Solve it inside the module first; then an existing `ScriptMgr`/lifecycle hook; a new core seam only as a generic concept, kept in the small host boundary, and proposed upstream.
- **Strict SQL & typed packet contracts:** Use `runtime/CoreSqlColumns.h` (`TB_COL_*`) for core tables (VMaNGOS `core` `ASSERT`s on unknown SQL columns) and regenerate `VmangosSessionHandlers.h` (`python vmangos-compat/gen_session_handlers.py <core-root>`) whenever `core` packet handler signatures change.
- Coupling audit on core changes: `rg -n 'GetBot\(\)|SetBot\(|\bm_bot\b|sPlayerBotMgr|PlayerBotEntry' src` must stay explainable.

## Donors and references

Local reference checkouts (`TortoiseBots-original-dev`, `tortoise-wow-original-dev`, `vmangos-ileboi-playerbots`, and `Archive Projects\Turtle wow`) are strictly **read-only**; look `mod-playerbots` code up online. **Harvest behaviour, not architecture**: understand the donor behaviour, check donor commit history for reverts or temporary hacks before porting, reimplement inside `TortoiseBots-extended` (`host/` adapters and `HeadlessSessionMgr` callbacks), test it, and record provenance. Never vendor a donor tree or expand host coupling to ease a port.

- **Concurrency patterns (`vmangos-ileboi-playerbots`):** When fixing bot thread-safety bugs, queue cross-thread packets/chat under a mutex and drain via `std::queue::swap()` on `UpdateAI`, guard shared static caches with `std::shared_mutex`, and synchronize multi-bot group state via central mutex-guarded state maps rather than mutating another bot's `AiObjectContext`.
- **Do NOT** port `ScaleBotActivity()` activity throttling (bots stay alive per `DisableActivityPriorities = 0`) or overwrite `data/sql/{world,character}/` migrations with static `PlayerBots/sql/` dumps.

Lookup order: gameplay/class AI/CC/movement → mod-playerbots; sessions/lifecycle → the current core; Turtle spells/talents/items → core data (DBCs in `../tortoise-docker/data/dbc`, world DB).

## Working rules

- **Configuration:** a key's code fallback (`Get*Default`) must equal the value the shipped template sets, and a commented example must show the value that actually runs — otherwise deleting a line silently changes behaviour. A key that is read but unused says so in the template.
- **SQL:** migrations go to `data/sql/world/` or `data/sql/character/` (the core's updater reads the module source tree, folder names must match `Database.AutoUpdate.*UpdateName`), named `YYYYMMDDHHMMSS_<world|char>.sql`, idempotent. Never edit an applied migration — add a new one.
- **Performance:** nothing per bot tick hits the DB, scans the world or rebuilds strategy graphs; startup caches are built in one pass (O(rows), never item × template loops); expensive diagnostics are opt-in. Measure rather than guess.
- **Edits:** when adding a declaration or line next to an existing one, check `git diff` for accidental removals (`-` lines) before committing; count prepared-statement placeholders against columns.
- **Comments:** write the fix, and a comment only where the code cannot explain itself (a non-obvious *why*: a core quirk, a timing trap, a deliberate trade-off). No comments that narrate the change, restate the code, or point at where it came from (issue/PR numbers, "fixes X", "ported from mod-playerbots", "per review", dates, audit numbers). That history belongs in the commit message and the pull request description.
- **IMPORTANT — Commit scope (strict 1:1 rule for all `core`, `TortoiseBots-extended`, and module commits):** Keep one independently reviewable fix, feature, tooling/CI change, or cleanup per commit — never bundle unrelated changes together. Include the documentation and validation needed for that change (or record docs updates cleanly). When importing a donor commit series, always preserve one target commit per donor commit (1:1) and record the donor SHA.
- **Git:** check `git status --short` before and after; never stage, reset or discard changes you did not make.

## Validation

Use the smallest check that proves the change, and never report runtime behaviour you only read in code.

- Docs/config text only: `bash tools/verify_all.sh` (OKF, surface, wiring, unit and decision-trail tests; ~30 s with 12 parallel test jobs) and `git diff --check`.
- Module C++: one cached build after the batch is coherent — the Docker dev loop in `../tortoise-docker` (`./dev/build-playerbots`, then `./dev/restart-server`; it builds the live `TortoiseBots` checkout). Read that repo's README first; never run destructive Docker/DB commands unless asked.
- Runtime: the smallest relevant check (server boots, module loads, bot enters world and acts, clean logout/shutdown, no DB/session errors in the log).
- Core-seam or build-gating change: module build while iterating, full module ON/OFF matrix before handing over.
- VMaNGOS pre-apply & contract checks: `python tools/prepare_vmangos_migrations.py --core <core-checkout>` (read-only migration preflight), `python -B -m unittest discover -s tools -p test_vmangos_port.py`, and `tools/verify_penqle_host_contract.sh` (note: `--core` legacy PlayerBots check fails by design when `BUILD_PLAYERBOTS=OFF`).
- **All** Windows VMaNGOS test builds and migration staging MUST go exclusively in `C:\Users\Admin\AntigravityProfiles\Projects Twow\vmangos-test-builds` (`build-tortoisebots` with `-DMODULE_TORTOISEBOTS=static -DBUILD_PLAYERBOTS=OFF`, `build-core-only` with `-DMODULE_TORTOISEBOTS=disabled -DBUILD_PLAYERBOTS=ON`, `build-all-modules`, and `staging-repack-sql`). **Never** create test build folders inside `TortoiseBots-extended`, `core`, `Turtle wow modules`, or any individual module folder.

## Reporting

End each task with: files changed (core vs module), any new host hook and why, builds/tests run and what was not run, runtime evidence, open issues and provenance.

## Continuous Tracking Docs (Plans / Audits / History)

Maintain three distinct, continuous master files in `docs/` (registered in `docs/manifest.yaml`, validated by `python3 tools/verify_okf.py`). **Never** create separate `.md` files per plan, per audit, or per history entry.

| Domain | Master file | Fixed structure |
| :--- | :--- | :--- |
| **Plans** | [`docs/PLANS.md`](docs/PLANS.md) | Frontmatter -> Current plan -> Overview -> Source categorization rule -> Plan tracker -> Completed plans -> Plan timeline (newest first) -> Plan policy |
| **Audits** | [`docs/AUDITS.md`](docs/AUDITS.md) | Frontmatter -> Current audit -> Overview -> Source categorization -> Source repository index -> Audit tracker -> detailed audit sections -> Port Candidates -> Audit timeline (newest first) -> Audit policy |
| **History** | [`docs/CHANGELOG_HISTORY.md`](docs/CHANGELOG_HISTORY.md) | Frontmatter -> Overview -> Timeline (newest first) -> Complete fork commit ledger -> Verification summary -> How to update this file |

### Layout Lock (do not change)

- **Criticality:** Record Criticality independently of Status and Progress. Use Critical for a demonstrated blocker or severe data-loss risk, High for major stability or gameplay impact, Medium for a bounded functional impact, Low for minor improvements, and Unrated when impact is unclear. Explain the rating in the existing evidence or next-step field. Candidate ratings apply to the donor SHA; plan and audit tracker ratings describe the scope. Update Criticality whenever you add or revise a plan, audit, or candidate. Start each dated audit timeline entry with `- Criticality: <level>` for the overall finding. Reassess provisional ratings using the evidence observed during the review.

- **One living plan and one living audit:** Keep the single paragraph under `## Current plan` in [`docs/PLANS.md`](docs/PLANS.md) and `## Current audit` in [`docs/AUDITS.md`](docs/AUDITS.md) current, grounded in existing evidence, and refresh it together with the affected detail entries and tracker rows in place at each scoped update. Keep tracker tables as supporting detail under their exact existing headings and column schemas, preserve all dated timeline entries and historical records, and preserve existing `Port Candidates` rows. Do not create separate per-plan or per-audit files.
- **Maintain this component's master docs in the same change.** Update `docs/PLANS.md`, `docs/AUDITS.md`, and `docs/CHANGELOG_HISTORY.md` where affected. Edit existing rows in place and use the established timeline and ledger insertion points. Preserve the current headings, section order, table headers, column order, and insertion formats. The master changelog pulls these files through its sync.
- **Implementation versus verification:** Set plan progress to 100% once all scoped implementation is committed, and audit progress to 100% once all scoped findings are recorded. Keep Status as `In progress` while compilation, testing, or runtime validation is pending. Name the outstanding check in `Next step` or `Outcome` and record its result in the history when observed. Use a lower percentage while scoped implementation or audit work remains.
- **Never** rename the three files, reorder top-level sections, remove/rename fixed tables, or change table column order/headers. Keep YAML frontmatter ids `plans`, `audits`, `changelog-history` and manifest entries unchanged. Only append rows or add dated timeline entries in the designated places.
- **Plans tables** use exactly `| Plan | Status | Progress | Port / Source | Scope | Linked commits | Next step | Criticality |` in the Plan tracker and `| Plan | Status | Progress | Port / Source | Scope | Linked commits | Outcome / evidence | Criticality |` in Completed plans. Use plain readable plan titles. **Do not introduce coded ID prefixes or letter/number plan or audit codes.** Use plain readable titles.
- **Audit tracker** uses exactly `| Audit | Date | Status | Progress | Port / Source | Scope | Linked commits | Outcome | Criticality |` with plain readable audit names (for example `PlayerBots donor audit (T-imothy, Shyalya, ileboi)`, `ComfyCraft audit fixes`, `Donor licensing & release-gate audit`, `TortoiseBots baseline provenance scan`).
- **Progress and linked commits:** `Progress` is a percentage from `0%` to `100%`. `Linked commits` lists only verified component-repository commit SHAs (checked with `git rev-parse --verify <sha>^{commit}`) or `—` when none exist; never invent SHAs. After every commit or audit, update the affected row's `Status`, `Progress`, `Linked commits`, `Next step`/`Outcome`, plus the timeline entry and history ledger. The pull-based sync validates commit links and renders progress automatically; never reorder columns or reintroduce coded IDs.
- **Port Candidates** section heading is exactly `## Port Candidates`; table header exactly `| Port / Source | Component | Donor SHA | Date | Title | Status | Target / Evidence | Criticality |`. Append new candidate rows at the end of the table; update `Status`/`Target / Evidence` in place when things land or are rejected; never reorder columns or rows.
- **Fixed status vocabulary:** `Ported`, `Covered`, `In dump`, `Partial`, `Candidate`, `Deferred`, `Not Ported`, `Superseded`.
- **Fixed Port / Source categories:** `TortoiseWoW`, `herzeleid1337`, `mserajnik`, `Shyalya`, `T-imothy`, `ileboi`, `comfycraft`, `Thorsten42`, `mod-playerbots`, `mod-dungeon-clear`, `mod-ah-bot-plus`, `vmangos`, `TortoiseBots`, `Local` (use `Multiple` only in plan/audit registers where a plan/audit spans several non-sole sources). Categorize by normalized remote owner + branch; fold checkout-folder aliases to the category (`tortoise-wow-T-imothy-playerbots` -> `T-imothy`, `twow-playerbots-Shyalya` -> `Shyalya`, `vmangos-ileboi-playerbots` -> `ileboi`/`ileboii`, `comfycraft-source-main` -> `comfycraft`, `TortoiseBots-original-dev`/`-main` -> `TortoiseBots`, etc.).
- **Timeline insertions:** prepend new entries at the top of the relevant timeline as `### YYYY-MM-DD ? Title` followed by bullets. Newest first. Never rewrite, delete, or reorder existing timeline entries.
- Keep internal Markdown links resolving relative to the file; run `python3 tools/verify_okf.py` after documentation edits.

### Tracking rules

- **Automatic docs update on audit, planning, or commit:** Whenever an audit or planning task is initiated in `TortoiseBots-extended`, automatically update [`docs/AUDITS.md`](docs/AUDITS.md) and/or [`docs/PLANS.md`](docs/PLANS.md) in the same task without waiting for a separate prompt. Whenever any commit is created in `TortoiseBots-extended`, automatically record it in [`docs/CHANGELOG_HISTORY.md`](docs/CHANGELOG_HISTORY.md) (timeline + ledger row) and update the affected plan/audit rows in `docs/`.
- **Categorize by normalized repository author/owner** (remote owner + branch), not by folder name or shared repo slug.
- **Pull-based sync into `Twow-Master-Changelog`:** the changelog agent reads these masters and Git histories to refresh `MASTER_OVERVIEW.md` and `index.html` (unified progress on Overview; per-author progress and filterable candidate dashboard on Authors tab). This is a pull-only master sync: component agents keep these masters current and do **not** hand-edit `Twow-Master-Changelog`.
- **Audit workflow:** when asked to audit a donor checkout or another location, append findings/candidates to the Port Candidates table in [`docs/AUDITS.md`](docs/AUDITS.md), update the Audit tracker/detail section and timeline, and update [`docs/PLANS.md`](docs/PLANS.md) if a plan/follow-up is needed. When commits land, record them in [`docs/CHANGELOG_HISTORY.md`](docs/CHANGELOG_HISTORY.md) and mark the candidate row landed in `AUDITS.md`.
- **Every commit updates history:** after any `TortoiseBots-extended` commit (code, SQL, config, build, or docs), prepend a dated timeline entry and append a ledger row to [`docs/CHANGELOG_HISTORY.md`](docs/CHANGELOG_HISTORY.md), including subject, port category/donor SHA when applicable, changed files, and observed verification. Keep verification levels distinct (source/doc vs compile/link vs SQL vs startup vs in-game); never invent results.
- Docs-only tasks must not modify component source, SQL, config, or build outputs; run `python3 tools/verify_okf.py` and `git diff --check`.
