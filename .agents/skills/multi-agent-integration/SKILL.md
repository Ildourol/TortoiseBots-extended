---
name: multi-agent-integration
description: Orchestrate 1-20 DeepSeek/OpenCode workers in T3 Code with disjoint scopes, isolated builds/databases, independent review and evidence-based integration.
---

# Multi-agent integration

Follow `AGENTS.md` ("Agent ownership and parallel integration", "Git, commits and provenance", "Validation and reporting"). This skill defines the workflow.

## Roles

- **Lead/orchestrator:** owns shared branch, final migration filename allocation, shared masters (`docs/PLANS.md`, `docs/AUDITS.md`, `docs/CHANGELOG_HISTORY.md`), conflict resolution, integration and acceptance. Never simulates delegation; if a provider/model is unavailable, report it rather than falling back silently.
- **Research/review workers:** read-only audits with a pinned base SHA, exact scope, permitted read-only references and required output format (evidence `path:line`, findings ranked by severity, replacement/owner, tests/negative fixtures, confidence/blockers).
- **Implementation workers:** only assigned strictly disjoint file sets; never edit masters, SQL table/record scopes, shared caches or shared branches; propose fixups/patches or work in isolated worktrees.
- **Test/build worker:** owns one dedicated build/staging directory under `vmangos-test-builds\agent-builds\<task>` and disposable DB/ports; reports exact commands/exits, never claims unexecuted checks.

## Procedure

1. **Discovery.** Record branch/HEAD/remotes/dirty state, baseline SQL hashes, existing policy files/skills/agents, and host/core revisions. Never reset, stash or switch a shared checkout. Never write outside authorized paths.
2. **Parallel read-only audit.** Partition disjoint inspection scopes across as many workers as needed (1–20). Collect evidence; resolve disagreements by source/test evidence, not votes. Write temporary reports only under the approved staging temp area; no per-audit repository docs.
3. **Shared conflict register.** Add/refresh a conflict register in the existing audit master (`docs/AUDITS.md`) with columns `Path | Section | Current rule | Evidence | Risk | Replacement | Owner | Test`; update affected plan rows.
4. **Disjoint implementation.** Use isolated worktrees/branches or strictly disjoint files; serialize edits that build on uncommitted changes. Each worker gets base SHA, allowed paths, exclusions, dependencies/order, expected evidence. No worker publishes, pushes, rewrites history, creates remote issues/PRs or changes live DB/server.
5. **Independent final review.** Fresh reviewer compares whole diff to baseline and contract: lost rules, contradictory clauses, scope creep, incorrect host assumptions, unsafe SQL advice, duplicate tooling. Fix confirmed issues within scope. Use a new delegate for re-checks with original brief + prior findings.
6. **Integration and tracking.** Integration agent applies approved logical commits (one independently reviewable change per commit; donor series 1:1 with provenance). Track each substantive change/audit once; administrative tracking-only updates are exempt and may be batched. Never put a commit's own SHA in itself. Update plan/audit rows and history in place per Layout Lock; never hand-edit `Twow-Master-Changelog`.
7. **Final verification.** Run the minimum applicable gate (`AGENTS.md`), record exact commands/exit/output and what was not run; verify immutable SQL checksums, baseline/snapshot fingerprints, tracked layouts/links/SHAs, no unauthorized source/SQL/config/core/reference changes, and preserved pre-existing work. Report blockers honestly; do not claim a clean worktree if pre-existing changes remain.

## Evidence template for workers

- Base SHA / scope / read-only references.
- Exact commands and outputs; changed paths.
- Findings: severity, `path:line`, observed behavior/value, conflict/risk, recommended replacement/owner, negative fixture/check.
- Confidence, assumptions, blockers.
