---
name: evidence-first-audit
description: Audit donors, AI behavior and SQL/data provenance with source hierarchy, donor history/licence checks and explicit evidence/verification levels.
---

# Evidence-first donor and AI audit

Use `AGENTS.md` ("Source authority and evidence-first audits") and [`docs/developers/donor-hierarchy.md`](../../../docs/developers/donor-hierarchy.md), [`docs/developers/licensing-audit.md`](../../../docs/developers/licensing-audit.md). Read-only by default.

## Authority order

1. Maintainer solo-GM task/owner spec, explicit player controls, bot responsiveness, opt-in/off-by-default rules, optionality and safety.
2. Observed target Turtle WoW 1.18.1 client/active-realm runtime.
3. Original Turtle 1.18.1 source/data/patch notes for intended custom gameplay/content (read-only reference flag; never edit).
4. Active VMaNGOS host (`Ildourol/core`) declarations, call sites, schema, transport/lifecycle and converted world snapshot for actual behavior.
5. Stock VMaNGOS for shared Vanilla mechanics/infrastructure where Turtle does not intentionally differ.
6. Local Extended module code/tests/docs; original module (`TortoiseBots-original-dev`) for established behavior/commands unless an approved local divergence exists.
7. External donors: `mod-playerbots` first for mature stock-era gameplay/AI behavior, then historical forks as secondary corroboration/precedent. Never automatic authority; newer is not automatically better.

## Procedure

1. **Pin evidence.** Record donor repository, branch, full SHA, file paths/lines, licence grant variant and notices; original Turtle/module/active host revisions. Treat reference checkouts and generated indexes as read-only; never edit them or vendor donor trees.
2. **Check donor history.** Inspect commits and follow-ups for reverts, temporary hacks, supersession or platform assumptions before accepting behavior. Reimplement behavior natively; never transplant donor architecture or expand host coupling for convenience.
3. **Verify target availability.** Confirm each spell/talent/item/quest/creature/mechanic exists in target data (original Turtle 1.18.1 for custom content, active host schema/DBC/DB for runtime), and adapt to client build 1.18.1/1.12, ranks, resources, packets, pathfinding and content. Strip TBC/WotLK assumptions.
4. **Classify and rate findings.** Use: confirmed defect, intentional divergence, missing functionality, compatibility risk, optimization candidate, unresolved discrepancy. Record observed vs expected, affected files/records, evidence, impact, confidence, dependencies, proposed correction/tests. A difference is not proof of a bug; differing values alone never prove a bug. Provisional Criticality applies to donor SHA candidates; scope ratings are separate; reassess on evidence.
5. **Gate acceptance.** For a candidate to be `Ported`/`Covered`/`In dump`, require target landing evidence (file/SQL/commit), donor full SHA, licence status (compatible/notices retained; unresolved headerless data requires owner approval + open audit row), donor history check and verification level. Mark `Candidate`, `Deferred`, `Not Ported`, `Superseded` honestly; update rows in place and append new rows only at the end of the Port Candidates table.
6. **AI behavior acceptance (future tests):** explicit order precedence, strategy selection, combat/noncombat transitions, resource usage, class/rank availability, movement, questing, gearing and bot progression as relevant. Keep solo-GM scope without ignoring real crash/trust-boundary/data-loss defects. Keep source review, compile/link, SQL, startup, runtime and in-game evidence distinct; never promote source review to runtime proof.

## Output

Evidence table (`path:line`, observed, expected, severity/disposition), donor/licence/history evidence, exact commands/exit if any, proposed replacements with owning file, negative fixtures, confidence/assumptions/blockers.
