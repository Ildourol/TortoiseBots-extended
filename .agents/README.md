# Local agent procedures and roles

These files are procedural guidance and role definitions; `AGENTS.md` remains the authoritative repository policy. They never grant permission to edit core/reference checkouts, publish, rewrite history, deploy or mutate live databases.

## Skills (`.agents/skills/`)

| Skill | Use |
| :--- | :--- |
| [`host-compatibility`](skills/host-compatibility/SKILL.md) | Host adapter, typed packets, lifecycle and build matrix work for active VMaNGOS vs original Turtle layout. |
| [`migration-management`](skills/migration-management/SKILL.md) | Immutable module migration manifest/preflight staging, `module_migrations` ledger and read-only index contract. |
| [`multi-agent-integration`](skills/multi-agent-integration/SKILL.md) | 1–20 worker T3 orchestration, disjoint scopes, conflict register, independent review and integration. |
| [`evidence-first-audit`](skills/evidence-first-audit/SKILL.md) | Donor/AI/SQL provenance audits with source hierarchy, donor history and licence gates. |
| [`thread-performance-review`](skills/thread-performance-review/SKILL.md) | Thread ownership, lock/lifetime/shutdown review and measured hot-path performance. |
| [`module-development-verification`](skills/module-development-verification/SKILL.md) | Module coding rules, minimum verification gate matrix and evidence reporting. |

## Agent definitions (`.agents/agents/`)

| Role | Owns |
| :--- | :--- |
| [`orchestrator`](agents/orchestrator.md) | Shared branch, policy precedence, filename allocation, tracking masters, integration/acceptance. |
| [`policy-auditor`](agents/policy-auditor.md) | Read-only governance/tracking/OKF/skills audit. |
| [`migration-auditor`](agents/migration-auditor.md) | Read-only migration/snapshot/ledger/preflight audit. |
| [`host-compatibility-engineer`](agents/host-compatibility-engineer.md) | Scoped host adapter/typed packet/lifecycle/build-matrix implementation. |
| [`builder-test-engineer`](agents/builder-test-engineer.md) | Isolated per-task build/staging directory and verification evidence. |
| [`independent-reviewer`](agents/independent-reviewer.md) | Adversarial whole-diff review against baseline/brief/contract. |

## Minimum docs/governance gate

```text
python tools/verify_okf.py
python tools/verify_policy_docs.py
python tools/verify_migration_policy.py
python -B -m unittest discover -s tools -p "test_verify_policy_docs.py"
python -B -m unittest discover -s tools -p "test_verify_migration_policy.py"
python -B -m unittest discover -s tools -p test_vmangos_port.py
git diff --check
```

For full code/config/host work run `bash tools/verify_all.sh` with a working Python (`python3` or `python`; set `PYTHON` explicitly). It checks policy docs, commands, released/immutable migrations, module surface, wiring, unit tests, host contract and config gates; absent optional siblings are reported as skipped, not passed.
