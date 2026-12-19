#!/usr/bin/env bash
set -euo pipefail

HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT_DIR="$(cd "${HERE}/.." && pwd)"
cd "${ROOT_DIR}"

# Resolve a working Python. On Windows Git Bash, python3 may be the
# Microsoft Store stub that exits non-zero; prefer a working python3, then
# python, or fail loudly (never silently skip Python checks).
PYTHON_BIN="${PYTHON:-}"
if [[ -z "${PYTHON_BIN}" ]]; then
    for candidate in python3 python; do
        if command -v "${candidate}" >/dev/null 2>&1 && "${candidate}" -c 'import sys' >/dev/null 2>&1; then
            PYTHON_BIN="${candidate}"
            break
        fi
    done
fi
[[ -n "${PYTHON_BIN}" ]] || { echo "FAIL: no working Python (python3/python) found; set PYTHON." >&2; exit 1; }
"${PYTHON_BIN}" -c 'import sys' >/dev/null 2>&1 || { echo "FAIL: PYTHON='${PYTHON_BIN}' does not run" >&2; exit 1; }
echo "Using Python: ${PYTHON_BIN}"

echo "=== 1. Verifying Open Knowledge Format (OKF) Docs ==="
"${PYTHON_BIN}" tools/verify_okf.py
"${PYTHON_BIN}" tools/verify_policy_docs.py
"${PYTHON_BIN}" tools/verify_manual_value_types.py
echo "OK OKF docs and policy/tracking verified."

echo ""
echo "=== 1b. Verifying .bot Command Table Against Docs ==="
"${PYTHON_BIN}" tools/verify_command_docs.py
echo "OK Command table documented."

echo ""
echo "=== 1c. Verifying Released SQL Migrations Are Unchanged ==="
# The active VMaNGOS host tracks migrations by ID/filename and the original
# Turtle host by content hash: neither permits editing an applied migration.
# Check immutable baseline refs plus the snapshot manifest and working tree.
for base in origin/main origin/vmangos-bots origin/dev; do
    if ! git rev-parse -q --verify "${base}" >/dev/null 2>&1; then
        if [[ "${base}" == "origin/dev" ]]; then
            echo "SKIPPED: ${base} not available (checkout has no dev branch)"
            continue
        fi
        echo "FAIL: immutable baseline ref ${base} is missing; cannot verify migration immutability" >&2
        exit 1
    fi
    base_ref="${base}"
    if [[ "${base}" == "origin/vmangos-bots" ]]; then
        # Include uncommitted working-tree changes against the pushed baseline.
        changed=$(git diff --name-only --diff-filter=MDR "${base_ref}" -- data/sql)
    else
        changed=$(git diff --name-only --diff-filter=MDR "$(git merge-base "${base_ref}" HEAD)" -- data/sql)
    fi
    if [[ -n "${changed}" ]]; then
        echo "Migrations released on ${base} must not change; add a new migration instead:"
        echo "${changed}"
        exit 1
    fi
done
# Working-tree and staged changes against HEAD for tracked immutable files.
changed=$(git diff --name-only --diff-filter=MDR HEAD -- data/sql)
if [[ -n "${changed}" ]]; then
    echo "Working-tree migration changes are not allowed; add a new migration instead:"
    echo "${changed}"
    exit 1
fi
"${PYTHON_BIN}" tools/verify_migration_policy.py ${TORTOISE_CORE:+--core "${TORTOISE_CORE}"}
echo "OK Released migration baselines, manifest and working tree unchanged."

echo ""
echo "=== 2. Verifying Tortoise Core Module Surface ==="
bash tools/verify_tortoise_surface.sh
echo "OK Module surface verified."
"${PYTHON_BIN}" tools/check_eluna_guards.py

echo ""
echo "=== 3. Verifying Action & Trigger Wiring ==="
"${PYTHON_BIN}" tools/verify_action_trigger_wiring.py | grep -E "^(queued=|known|skip)"
echo "OK Action and trigger wiring verified (0 missing live creators)."

echo ""
echo "=== 4. Running Engine Unit Tests (discovered: tools/test_*.py) ==="
# Make every tool read text as UTF-8 regardless of the Windows locale.
export PYTHONUTF8=1
"${PYTHON_BIN}" -m unittest discover -s tools -p 'test_*.py'
if [[ -z "${TORTOISE_CORE:-}" ]]; then
    echo "SKIPPED: core-side repop door checks (set TORTOISE_CORE=<core checkout>; the VM build gate runs them)"
fi
echo "OK Engine unit tests passed."

echo ""
echo "=== 5. Running Standalone Policy Tests ==="
if command -v g++ >/dev/null 2>&1; then
    JOBS="${JOBS:-$(nproc 2>/dev/null || echo 4)}"
    BUILD_DIR="$(mktemp -d "${TMPDIR:-/tmp}/tortoisebots-verify-tests.XXXXXX")"
    trap 'rm -rf "${BUILD_DIR}"' EXIT
    export BUILD_DIR

    for mode in turtle vmangos; do
        defines=()
        if [[ "$mode" == "vmangos" ]]; then
            defines=(-DTORTOISEBOTS_VMANGOS_HOST=1)
        fi
        g++ -std=c++17 -Wall -Wextra -Itools/fixtures/vmangos_opcode "${defines[@]}" \
            tools/fixtures/vmangos_opcode/test_opcode.cpp -o "${BUILD_DIR}/test_bot_opcode_${mode}"
        "${BUILD_DIR}/test_bot_opcode_${mode}"
    done
    # Special case: needs a writable scratch directory as its argument.
    g++ -std=c++17 -Wall -Wextra -pedantic tools/test_log_file_rotation.cpp -o "${BUILD_DIR}/test_log_file_rotation"
    "${BUILD_DIR}/test_log_file_rotation" "${TMPDIR:-/tmp}"

    # Special case: the run trace's file writer builds from its own source and needs the thread library.
    g++ -std=c++17 -Wall -Wextra tools/test_run_trace_writer.cpp runtime/RunTraceWriter.cpp -pthread -o "${BUILD_DIR}/test_run_trace_writer"
    "${BUILD_DIR}/test_run_trace_writer" "${TMPDIR:-/tmp}"

    # Special case: the combat monitor's two-thread race test needs the stub
    # config, the service TU and ThreadSanitizer (TSan on this WSL needs
    # setarch -R; without it it aborts with "unexpected memory mapping").
    g++ -std=c++17 -O1 -g -fsanitize=thread -DCOMBAT_MONITOR_TEST_CONFIG -I. -Itools/tsan_stubs \
        tools/test_combat_monitor_service_race.cpp runtime/CombatMonitorService.cpp \
        -o "${BUILD_DIR}/test_combat_monitor_service_race" -pthread
    setarch "$(uname -m)" -R "${BUILD_DIR}/test_combat_monitor_service_race"

    # Special case: the combat monitor's service test needs the stub config
    # and the service TU (same seam as the race test, no sanitizer).
    g++ -std=c++17 -Wall -Wextra -DCOMBAT_MONITOR_TEST_CONFIG -I. -Itools/tsan_stubs \
        tools/test_combat_monitor_service.cpp runtime/CombatMonitorService.cpp \
        -o "${BUILD_DIR}/test_combat_monitor_service"
    "${BUILD_DIR}/test_combat_monitor_service"

    # Special case: the decision capture's tick-time assertion (2 ms per tick)
    # is a release-build budget, so this test is built with -O2. It is enforced
    # unless TB_RELAX_TIMING=1 is set on a busy shared box (see the test's header comment).
    g++ -std=c++17 -O2 -Wall -Wextra tools/test_decision_capture_codec.cpp \
        -o "${BUILD_DIR}/test_decision_capture_codec"
    "${BUILD_DIR}/test_decision_capture_codec"

    # Special case: the decision capture's file side builds with the run trace
    # writer it queues through and needs the thread library.
    g++ -std=c++17 -O2 -Wall -Wextra tools/test_decision_capture_files.cpp \
        runtime/RunTraceWriter.cpp runtime/DecisionCaptureFiles.cpp -pthread \
        -o "${BUILD_DIR}/test_decision_capture_files"
    "${BUILD_DIR}/test_decision_capture_files"

    # Special case: the replay tool is not a discovered test. Build it and replay
    # the committed synthetic fixture through its own `run` command.
    g++ -std=c++17 -O2 -Wall -Wextra tools/replay_decisions.cpp -o "${BUILD_DIR}/replay_decisions"
    "${BUILD_DIR}/replay_decisions" run tools/fixtures/decisions/synthetic-pull.json

    # Every other standalone test: discover the sources, compile and run in parallel.
    mapfile -t CPP_TESTS < <(printf '%s\n' tools/test_*.cpp | grep -v '^tools/test_log_file_rotation\.cpp$' | grep -v '^tools/test_run_trace_writer\.cpp$' | grep -v '^tools/test_combat_monitor_service_race\.cpp$' | grep -v '^tools/test_combat_monitor_service\.cpp$' | grep -v '^tools/test_decision_capture_codec\.cpp$' | grep -v '^tools/test_decision_capture_files\.cpp$')

    compile_one() {
        local src="$1" name
        name="$(basename "${src}" .cpp)"
        if ! g++ -std=c++17 -Wall -Wextra "${src}" -o "${BUILD_DIR}/${name}" 2> "${BUILD_DIR}/${name}.compile.log"; then
            echo "COMPILE FAILED: ${name} (last 20 lines):"
            tail -n 20 "${BUILD_DIR}/${name}.compile.log" | sed 's/^/    /'
            return 1
        fi
        rm -f "${BUILD_DIR}/${name}.compile.log"
    }

    run_one() {
        local src="$1" name
        name="$(basename "${src}" .cpp)"
        [[ -x "${BUILD_DIR}/${name}" ]] || return 0 # compile failure already reported
        if ! "${BUILD_DIR}/${name}" > "${BUILD_DIR}/${name}.run.log" 2>&1; then
            echo "TEST FAILED: ${name} (output):"
            sed 's/^/    /' "${BUILD_DIR}/${name}.run.log"
            return 1
        fi
        rm -f "${BUILD_DIR}/${name}.run.log"
    }
    export -f compile_one run_one

    FAILED=0
    printf '%s\n' "${CPP_TESTS[@]}" | xargs -P "${JOBS}" -I{} bash -c 'compile_one "$@"' _ {} || FAILED=1
    printf '%s\n' "${CPP_TESTS[@]}" | xargs -P "${JOBS}" -I{} bash -c 'run_one "$@"' _ {} || FAILED=1

    if [[ "${FAILED}" -ne 0 ]]; then
        echo "Standalone policy tests FAILED."
        exit 1
    fi
    echo "OK $((${#CPP_TESTS[@]} + 6)) standalone policy tests verified (compiled and run in parallel, ${JOBS} jobs)."
else
    echo "SKIPPED: standalone C++ policy tests (no g++ on PATH)."
fi

echo ""
echo "=== 6. Running Decision Trail Self-Test ==="
"${PYTHON_BIN}" tools/check_decision_trail.py --self-test
echo "OK Decision trail self-test verified."

DBC_PATH="${DBC_PATH:-}"
if [[ -z "${DBC_PATH}" && -f "C:/Users/Admin/AntigravityProfiles/Projects Twow/Turtle wow server vmangos/Server/data/dbc/Spell.dbc" ]]; then
    DBC_PATH="C:/Users/Admin/AntigravityProfiles/Projects Twow/Turtle wow server vmangos/Server/data/dbc"
fi
if [[ -z "${DBC_PATH}" && -d "../tortoise-docker/data/dbc" ]]; then
    DBC_PATH="../tortoise-docker/data/dbc"
fi

if [[ -n "${DBC_PATH}" && -d "${DBC_PATH}" ]]; then
    echo ""
    echo "=== 6. Validating Premade Talent Presets against DBC ==="
    "${PYTHON_BIN}" tools/talents/validate_presets.py --dbc "${DBC_PATH}" --conf ai/playerbot/aiplayerbot.conf.dist.in
    echo "OK Talent presets verified."
else
    echo ""
    echo "SKIPPED: talent presets check (no DBC_PATH, verified repack DBC path or ../tortoise-docker/data/dbc found)"
fi

CORE_PATH="${TORTOISE_CORE:-}"
# Explicit --core <checkout> (documented form) or positional compatibility.
HOST_MODE="${VERIFY_ALL_HOST_MODE:-auto}"
while [[ $# -gt 0 ]]; do
    case "$1" in
        --core)
            [[ $# -ge 2 ]] || { echo "FAIL: --core requires a path" >&2; exit 1; }
            CORE_PATH=$2
            shift 2
            ;;
        --host)
            [[ $# -ge 2 ]] || { echo "FAIL: --host requires auto, vmangos or original" >&2; exit 1; }
            HOST_MODE=$2
            shift 2
            ;;
        --core=*)
            CORE_PATH=${1#--core=}
            shift
            ;;
        --host=*)
            HOST_MODE=${1#--host=}
            shift
            ;;
        --)
            shift
            break
            ;;
        -*)
            echo "FAIL: unknown verify_all.sh argument: $1" >&2
            exit 1
            ;;
        *)
            if [[ -z "${CORE_PATH}" ]]; then
                CORE_PATH=$1
            else
                echo "FAIL: unexpected verify_all.sh argument: $1" >&2
                exit 1
            fi
            shift
            ;;
    esac
done

if [[ -n "${CORE_PATH}" ]]; then
    [[ -d "${CORE_PATH}" ]] || { echo "FAIL: supplied core path does not exist: ${CORE_PATH}" >&2; exit 1; }
    echo ""
    echo "=== 7. Verifying Host Contract (${CORE_PATH}) ==="
    bash tools/verify_penqle_host_contract.sh --core "${CORE_PATH}" --host "${HOST_MODE}"
    echo "OK Host contract verified."
else
    # Active-host auto-detection when the verified workspace checkout exists;
    # --host-seam work must pass --core/TORTOISE_CORE and fail closed.
    if [[ -d "C:/Users/Admin/AntigravityProfiles/Projects Twow/Turtle wow core/core" ]]; then
        CORE_PATH="C:/Users/Admin/AntigravityProfiles/Projects Twow/Turtle wow core/core"
        echo ""
        echo "=== 7. Verifying Host Contract (auto-detected ${CORE_PATH}) ==="
        bash tools/verify_penqle_host_contract.sh --core "${CORE_PATH}" --host "${HOST_MODE}"
        echo "OK Host contract verified."
    elif [[ -d "../tortoise-wow" ]]; then
        echo ""
        echo "=== 7. Verifying Host Contract (legacy sibling ../tortoise-wow) ==="
        bash tools/verify_penqle_host_contract.sh --core "../tortoise-wow" --host "${HOST_MODE}"
        echo "OK Host contract verified."
    else
        echo ""
        echo "SKIPPED: host contract check (no verified --core path provided or auto-detected)"
    fi
fi

echo ""
echo "=== 8. Verifying Config Defaults vs Shipped Templates ==="
"${PYTHON_BIN}" tools/verify_config_defaults.py
"${PYTHON_BIN}" -m unittest tools/test_verify_config_defaults.py
echo "OK Config defaults verified."

echo ""
echo "=== 8b. Verifying Config Keys Are Actually Used ==="
"${PYTHON_BIN}" tools/verify_config_usage.py
"${PYTHON_BIN}" -m unittest tools/test_verify_config_usage.py
echo "OK Config usage verified."

echo ""
echo "=========================================="
echo "ALL TORTOISEBOTS CHECKS PASSED CLEANLY!"
echo "=========================================="
