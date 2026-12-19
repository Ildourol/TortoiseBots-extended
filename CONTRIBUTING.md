# Contributing to TortoiseBots

Thanks for helping make PlayerBots better for Tortoise WoW. Bug reports,
feature ideas, documentation improvements, testing, and code contributions are
all welcome.

## Working on this fork (Kept local VMaNGOS workflow)

This section governs local work in `Ildourol/TortoiseBots-extended` on the
`vmangos-bots` integration branch; the **Upstream contribution to TortoiseBots**
section below applies only when the maintainer explicitly directs a
contribution upstream.

- **Active host:** the custom Turtle 1.18.1 VMaNGOS core
  `C:\Users\Admin\AntigravityProfiles\Projects Twow\Turtle wow core\core`
  (`Ildourol/core`). The original Turtle host (`tortoise-wow-original-dev`) and
  original module (`TortoiseBots-original-dev`) are read-only references.
- **Local specification and approval:** the maintainer's task in the active T3
  thread, or an approved entry in `docs/PLANS.md`/`docs/AUDITS.md`, is the local
  specification and merge approval. A remote issue or PR is not required for
  local work; do not create remote issues, PRs or pushes without explicit
  instruction. Optional branches use `feat/<topic>`, `fix/<topic>` or
  `docs/<topic>`; never push `origin/main` or upstream remotes.
- **Agents:** follow [`AGENTS.md`](AGENTS.md) and the procedures under
  `.agents/skills/` / `.agents/agents/`. One T3 orchestration may run the
  authorized local stages with an independent final review for high-risk work.
- **Verification:** use the minimum gate in `AGENTS.md` (OKF, policy,
  migration-policy, unit tests and `git diff --check` for governance/docs);
  compile/link, SQL, startup and in-game evidence stay distinct. For the
  VMaNGOS build matrix, migration staging and snapshot rules, read
  [`docs/developers/vmangos-port.md`](docs/developers/vmangos-port.md).
- **Local database rules:** active module migrations live only in
  `data/sql/world/` and `data/sql/character/` named
  `YYYYMMDDHHMMSS_<world|char>.sql`. Applied, published, distributed, sealed or
  unknown-status migrations are immutable: never edit, rename, delete or move
  one; add a new forward migration. VMaNGOS tracks migrations by filename/ID,
  not by content hash (the original Turtle host's content hash/re-run behavior
  is original-host-only and never permission to edit an applied migration).
  `TortoiseBots` is skipped by the active core's `[ModuleSQL]` runner; stage
  character migrations through `tools/prepare_vmangos_migrations.py`, apply in
  filename order, verify, then register them in `characters.module_migrations`
  as `<id>_char.sql` under module `TortoiseBots` — never in
  `characters.migrations`. MariaDB is the local deployment database; preserve
  original-host portable SQL constraints on shared paths without requiring a
  local MySQL installation.

## Upstream contribution to TortoiseBots

The workflow below applies when the maintainer explicitly directs a
contribution to `gitlab.com/tortoisebots/TortoiseBots` (or its documented
upstream mirrors). The upstream target host is the original
[`tortoise-wow`](https://github.com/tortoise-wow/tortoise-wow) `main`
(AGPL-3.0), not the local VMaNGOS fork.

```text
issue  ->  your branch  ->  PR into dev (owner approves)  ->  dev into main (owner, release)
```

1. **Every upstream change has an issue.** Before a pull request, there is a
   **Feature spec** issue (what it does, how a player turns it on, its
   default, what it does not cover) or a **Bug report**. A **Feature request**
   is an idea; it becomes work once someone writes the spec for it. Search the
   existing issues first. A pull request without an issue is not merged.
2. **Work on your own branch**, named after what it is:

   | Branch | For |
   | :--- | :--- |
   | `feat/<topic>` | a new feature or improvement, e.g. `feat/hire-level` |
   | `fix/<topic>` | a bug fix, e.g. `fix/wand-on-fresh-mob` |
   | `docs/<topic>` | documentation only |

   Collaborators with write access push these branches to this repository;
   everybody else uses the same names on a fork. Never push to `dev` or
   `main` directly.
3. **Only finished features go to `dev`.** A pull request into `dev` brings a
   whole, working feature or a whole fix, never a first part of one. A feature
   that takes several pull requests lives on its own feature branch (for
   example `feat/dungeon-self-clear`) and the parts merge there; it comes to
   `dev` in one pull request once it is complete.
4. **The owner approves every merge into `dev`.** `dev` is where finished work
   waits for the next release; only the owner merges `dev` into `main` and
   makes releases.
5. **Big new features are opt-in.** A big new feature or system (a new mode,
   a new way of controlling bots) ships behind a config key that is off by
   default. Fixes and smaller behaviour improvements do not need one.
6. **Test it and say how.** Build, run, and check in game where it matters.
   Say clearly what you did not test.

Small fixes and documentation changes still need their issue, but the issue
can be short.

Using an AI agent? Read [`AGENTIC_GUIDELINES.md`](AGENTIC_GUIDELINES.md).

## Upstream core target and PR branch

Upstream TortoiseBots contributions target the `main` branch of
[`tortoise-wow`](https://github.com/tortoise-wow/tortoise-wow). Build and test
upstream integration changes against `main`.

Upstream pull requests target TortoiseBots' `dev` branch (or a feature branch,
see above), never `main`. (Local fork work uses the section at the top of this
file.)

## Project guidelines

- Keep TortoiseBots optional: the core must still build without the module.
- Prefer module-only changes. If a core change is necessary, explain the
  generic host capability it provides and why an existing seam is insufficient.
- Do not reintroduce direct bot coupling such as `WorldSession::GetBot()` or
  `m_bot` into normal core gameplay code.
- Keep SQL migrations in the appropriate `data/sql/world` or `data/sql/character`
  directory, use a timestamped `YYYYMMDDHHMMSS_<world|char>.sql` filename, and
  comment non-obvious statements. Module SQL must not contain line-start
  `DELIMITER` directives or `/*!...*/` statements (the active/core module
  updaters do not support them). Never edit, rename or delete an applied
  migration; add a new forward migration.
- Preserve original-host portable SQL constraints on shared paths (no
  MariaDB-only syntax such as `ADD COLUMN IF NOT EXISTS`; use the
  `information_schema` + `PREPARE` pattern for idempotent column changes, and
  design replay-safe statements where appropriate). The original Turtle
  updater hashes file content and re-runs changed files, while the active
  VMaNGOS host tracks IDs by filename; neither permits editing applied SQL, and
  neither makes multi-statement SQL transactional across DDL.
- If behavior is adapted from another project, name the source repository and
  commit in the pull request description, retain notices, and record the donor
  mapping in `docs/developers/data/donor-map.tsv` (new donors also in
  `docs/developers/licensing-audit.md`).
- Comment the code only where it cannot explain itself: a non-obvious reason,
  not a description of what the next line does. Leave issue and pull request
  numbers, "fixes ...", "ported from ..." and other history out of the code;
  they belong in the commit message and the pull request description.

## Pull requests

The description is for a person who has not seen your code. Keep it short and
plain, and fill in the template:

- **Issue:** the issue it belongs to (`Closes #123`) or the bug it fixes
  (`Fixes #123`). Required.
- **Added / Changed / Removed:** one line per item, in player or operator
  words ("Warlocks soulstone the healer"), not code words. Leave out a list
  that is empty.
- **How to use it:** the command or config key, and its default.
- **Testing:** what you built and checked, and what you did not.

Write it so the owner understands the pull request without opening the diff:

- Start with one or two plain sentences: what was wrong or missing, and what a
  player or server operator notices now. Example: "Hunters with a dismissed pet
  asked the database every few seconds; now they ask once a minute."
- No file names, function names, line numbers or code identifiers outside the
  "How to use it" commands and config keys. Code-level detail belongs in the
  commit messages and in review comments.
- Keep it short: a description longer than one screen is too long.

If a full build or runtime test is not available, say so clearly rather than
leaving the reviewer to guess. A description that does not say what changes
will be sent back.

## Licence of contributions

TortoiseBots is licensed under **AGPL-3.0-or-later OR GPL-2.0-or-later** (see
[`LICENSE`](LICENSE), [`LICENSE-GPL-2.0`](LICENSE-GPL-2.0) and
[`NOTICE.md`](NOTICE.md)). By opening a pull request or otherwise submitting a
contribution, you agree that:

- your contribution is licensed under AGPL-3.0-or-later OR GPL-2.0-or-later,
  the same terms as the rest of the project;
- you wrote it yourself, or you have the right to submit it under these terms;
- code copied or ported from another project (porting is welcome) keeps its original copyright and licence notice, is
  compatible with AGPL-3.0 (code from an AGPL-only donor stays AGPL-only),
  and its source repository and commit are named in
  the pull request (a new donor project also goes in
  [`docs/developers/licensing-audit.md`](docs/developers/licensing-audit.md)).

Do not submit code whose licence forbids this (proprietary, "non-commercial
only", GPL-2.0-only without an "or later" grant, or no licence at all).
