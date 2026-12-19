#!/usr/bin/env bash
set -euo pipefail

fail() {
    echo "TortoiseBots host-contract check failed: $*" >&2
    exit 1
}

usage() {
    cat <<'EOF'
Usage: tools/verify_penqle_host_contract.sh --core <core-checkout> [--host auto|vmangos|original]

Read-only source check for the generic host interfaces required by TortoiseBots.
  --host vmangos   active custom Turtle VMaNGOS host (Ildourol/core): src/game/Server/
                   headless/transport tokens, participant primitives, module CMake
                   phases and the legacy/PlayerBots mutual-exclusion guard.
  --host original  original Turtle host (tortoise-wow-original-dev): original
                   src/game/ layout and source-wide legacy coupling scan.
  --host auto      detect the layout from files present in --core (default).
Neither mode configures, builds or modifies the supplied core. Missing or
ambiguous checkouts fail closed; --core is required.
EOF
}

command -v rg >/dev/null 2>&1 \
    || fail "ripgrep (rg) is required to verify the generic host contract"

CORE_DIR=""
HOST_MODE="auto"
while [[ $# -gt 0 ]]; do
    case "$1" in
        --core)
            [[ $# -ge 2 ]] || fail "--core requires a path"
            CORE_DIR=$2
            shift 2
            ;;
        --host)
            [[ $# -ge 2 ]] || fail "--host requires auto, vmangos or original"
            HOST_MODE=$2
            shift 2
            ;;
        --help|-h)
            usage
            exit 0
            ;;
        *)
            fail "unknown argument: $1"
            ;;
    esac
done

[[ -n "$CORE_DIR" ]] || { usage >&2; exit 2; }
[[ -d "$CORE_DIR" ]] || fail "core directory does not exist: $CORE_DIR"
[[ -d "$CORE_DIR/src/game" ]] || fail "not a Tortoise core source tree: $CORE_DIR"

require_file() {
    local path=$1
    [[ -f "$CORE_DIR/$path" ]] || fail "required core file is missing: $path"
}

require_pattern() {
    local pattern=$1
    shift
    rg -n --quiet "$pattern" "$@" \
        || fail "required generic host contract is missing: $pattern (mode ${HOST_MODE})"
}

HAS_VMANGOS_LAYOUT=0
HAS_ORIGINAL_LAYOUT=0
[[ -f "$CORE_DIR/src/game/Server/SessionTransport.h" && -f "$CORE_DIR/src/game/Server/HeadlessSessionMgr.h" ]] && HAS_VMANGOS_LAYOUT=1
[[ -f "$CORE_DIR/src/game/SessionTransport.h" && -f "$CORE_DIR/src/game/HeadlessSessionMgr.h" ]] && HAS_ORIGINAL_LAYOUT=1

if [[ "$HOST_MODE" == "auto" ]]; then
    if [[ "$HAS_VMANGOS_LAYOUT" -eq 1 && "$HAS_ORIGINAL_LAYOUT" -eq 0 ]]; then
        HOST_MODE="vmangos"
    elif [[ "$HAS_ORIGINAL_LAYOUT" -eq 1 && "$HAS_VMANGOS_LAYOUT" -eq 0 ]]; then
        HOST_MODE="original"
    elif [[ "$HAS_VMANGOS_LAYOUT" -eq 1 && "$HAS_ORIGINAL_LAYOUT" -eq 1 ]]; then
        fail "ambiguous core layout: both VMaNGOS Server/ and original root SessionTransport/HeadlessSessionMgr headers exist; pass --host explicitly"
    else
        fail "unrecognized core layout (neither active VMaNGOS Server/ nor original Turtle src/game/ root headers found)"
    fi
fi

record_revision() {
    if git -C "$CORE_DIR" rev-parse --is-inside-work-tree >/dev/null 2>&1; then
        CORE_REVISION=$(git -C "$CORE_DIR" rev-parse HEAD)
        if [[ -n "$(git -C "$CORE_DIR" status --porcelain 2>/dev/null | head -n 1)" ]]; then
            CORE_REVISION="${CORE_REVISION} (dirty)"
        fi
    else
        CORE_REVISION=unknown
    fi
}

if [[ "$HOST_MODE" == "vmangos" ]]; then
    require_file src/game/Server/SessionTransport.h
    require_file src/game/Server/HeadlessSessionMgr.h
    require_file src/game/Server/HeadlessSessionMgr.cpp
    require_file src/game/Server/WorldSession.h
    require_file src/game/World.h
    require_file src/game/Handlers/CharacterCreation.h
    require_file src/game/LFT/LFTMgr.h
    require_file src/game/Battlegrounds/BattleGroundMgr.h
    require_file modules/CMakeLists.txt
    require_file modules/TortoiseBots/TortoiseBots.cmake

    require_pattern 'SessionTransport' "$CORE_DIR/src/game/Server/SessionTransport.h" "$CORE_DIR/src/game/Server/WorldSession.h"
    require_pattern 'Headless' "$CORE_DIR/src/game/Server/SessionTransport.h"
    require_pattern 'Network' "$CORE_DIR/src/game/Server/SessionTransport.h"
    require_pattern 'IsHeadless\(' "$CORE_DIR/src/game/Server/WorldSession.h"
    require_pattern 'InitHeadlessSession\(' "$CORE_DIR/src/game/Server/WorldSession.h"
    require_pattern 'CanPacketSend' "$CORE_DIR/src/game/Server/WorldSession.cpp"
    require_pattern 'CanPacketReceive' "$CORE_DIR/src/game/Server/WorldSession.cpp"
    for method in StartHeadlessSession StopHeadlessSession GetHeadlessSessionState; do
        require_pattern "$method" "$CORE_DIR/src/game/World.h"
    done
    for token in ReclaimForNetwork PromotePending; do
        require_pattern "$token" "$CORE_DIR/src/game/Server/HeadlessSessionMgr.cpp"
    done
    require_pattern 'CreateCharacter\(uint32 accountId' "$CORE_DIR/src/game/Handlers/CharacterCreation.h"
    for method in GetQueuedPlayers QueuePlayer LeaveQueue AcceptOffer; do
        require_pattern "$method" "$CORE_DIR/src/game/LFT/LFTMgr.h"
    done
    require_pattern 'GetQueuedParticipants' "$CORE_DIR/src/game/Battlegrounds/BattleGroundMgr.h"
    for phase in DISCOVERY POST_TARGETS; do
        require_pattern "$phase" "$CORE_DIR/modules/CMakeLists.txt"
    done
    require_pattern 'BUILD_PLAYERBOTS.*TortoiseBots|TortoiseBots.*BUILD_PLAYERBOTS' "$CORE_DIR/modules/CMakeLists.txt"
    require_pattern 'BUILD_PLAYERBOTS' "$CORE_DIR/modules/CMakeLists.txt"
    if rg -n 'BUILD_PLAYERBOTS[[:space:]]*=[[:space:]]*1' "$CORE_DIR/modules/TortoiseBots/TortoiseBots.cmake"; then
        fail "TortoiseBots.cmake must not force legacy BUILD_PLAYERBOTS on the active host"
    fi
    # Active host retains stock legacy VMaNGOS PlayerBots behind
    # #ifdef BUILD_PLAYERBOTS in shared files; those blocks are not
    # TortoiseBots coupling. Confirm the legacy sources are gated by the
    # CMake option instead of reusing the original layout's raw text scan.
    if ! rg -n --quiet 'BUILD_PLAYERBOTS' "$CORE_DIR/cmake/options.cmake"; then
        fail "active host BUILD_PLAYERBOTS option not found in cmake/options.cmake"
    fi
    record_revision
    echo "TortoiseBots active VMaNGOS host contract: OK (core ${CORE_REVISION}; legacy PlayerBots gated by BUILD_PLAYERBOTS=OFF)"
    exit 0
fi

if [[ "$HOST_MODE" == "original" ]]; then
    require_file src/game/SessionTransport.h
    require_file src/game/HeadlessSessionMgr.h
    require_file src/game/World.h
    require_file src/game/WorldSession.h
    require_file src/game/Handlers/CharacterCreation.h
    require_file src/game/LFT/LFTMgr.h
    require_file src/game/Battlegrounds/BattleGroundMgr.h

    require_pattern 'SessionTransport' "$CORE_DIR/src/game/SessionTransport.h" "$CORE_DIR/src/game/WorldSession.h"
    require_pattern 'Headless' "$CORE_DIR/src/game/SessionTransport.h"
    require_pattern 'Network' "$CORE_DIR/src/game/SessionTransport.h"
    require_pattern 'IsHeadless\(' "$CORE_DIR/src/game/WorldSession.h"
    require_pattern 'InitHeadlessSession\(' "$CORE_DIR/src/game/WorldSession.h"
    for method in StartHeadlessSession StopHeadlessSession GetHeadlessSessionState; do
        require_pattern "$method" "$CORE_DIR/src/game/World.h"
    done
    require_pattern 'CreateCharacter\(' "$CORE_DIR/src/game/Handlers/CharacterCreation.h"
    for method in GetQueuedPlayers QueuePlayer LeaveQueue IsQueued IsInOffer AcceptOffer; do
        require_pattern "$method" "$CORE_DIR/src/game/LFT/LFTMgr.h"
    done
    require_pattern 'GetQueuedParticipants' "$CORE_DIR/src/game/Battlegrounds/BattleGroundMgr.h"

    # Original layout: normal gameplay code must not carry the legacy
    # PlayerBots object/manager coupling.
    if rg -n 'GetBot\(|SetBot\(|\bm_bot\b|sPlayerBotMgr|PlayerBotEntry' "$CORE_DIR/src/game"; then
        fail "legacy PlayerBots coupling remains in normal original-host gameplay code"
    fi
    record_revision
    echo "TortoiseBots original Turtle host contract: OK (core ${CORE_REVISION})"
    exit 0
fi

fail "unsupported --host mode: ${HOST_MODE}"
