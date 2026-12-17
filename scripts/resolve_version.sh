#!/bin/sh
# Termprism dynamic SemVer resolver (Git tags as single source of truth)

set -eu

MODE="auto"
BUMP="patch"
FORMAT="version"
RUN_ID=""
FORCE_BUMP="0"
SYNC_TAGS="auto"
FALLBACK_BASE="3.0.0"

for arg in "$@"; do
    case "$arg" in
        --mode=*)      MODE="${arg#*=}" ;;
        --bump=*)      BUMP="${arg#*=}" ;;
        --run-id=*)    RUN_ID="${arg#*=}" ;;
        --tag)         FORMAT="tag" ;;
        --base)        FORMAT="base" ;;
        --version)     FORMAT="version" ;;
        --always-bump) FORCE_BUMP="1" ;;
        --sync)        SYNC_TAGS="1" ;;
        --no-sync)     SYNC_TAGS="0" ;;
        *)
            echo "resolve_version.sh: unknown argument '$arg'" >&2
            exit 2
            ;;
    esac
done

SCRIPT_DIR="$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)"
REPO_DIR="$(CDPATH= cd -- "$SCRIPT_DIR/.." && pwd)"

IN_GIT="0"
LAST_TAG=""
LAST_ANY_TAG=""
HEAD_STABLE_TAG=""
HEAD_BETA_TAG=""
BASE_VER="$FALLBACK_BASE"
COMMITS="0"
SHORT_SHA=""
DIRTY=""

pick_highest_stable_tag() {
    awk '
    BEGIN { bm=-1; bn=-1; bp=-1; best="" }
    /^v[0-9]+\.[0-9]+\.[0-9]+(-STABLE)?$/ {
        s = $0
        sub(/^v/, "", s)
        sub(/-STABLE$/, "", s)
        split(s, a, ".")
        m = a[1] + 0; n = a[2] + 0; p = a[3] + 0
        if (m > bm || (m == bm && n > bn) || (m == bm && n == bn && p > bp)) {
            bm = m; bn = n; bp = p; best = $0
        }
    }
    END { if (best != "") print best }
    '
}

pick_highest_beta_tag() {
    awk '
    BEGIN { bm=-1; bn=-1; bp=-1; bb=-1; best="" }
    /^v[0-9]+\.[0-9]+\.[0-9]+-beta\.[0-9]+$/ {
        s = $0
        sub(/^v/, "", s)
        split(s, parts, "-beta\\.")
        split(parts[1], a, ".")
        m = a[1] + 0; n = a[2] + 0; p = a[3] + 0; b = parts[2] + 0
        if (m > bm || (m == bm && n > bn) || (m == bm && n == bn && p > bp) ||
            (m == bm && n == bn && p == bp && b > bb)) {
            bm = m; bn = n; bp = p; bb = b; best = $0
        }
    }
    END { if (best != "") print best }
    '
}

pick_highest_any_tag() {
    awk '
    BEGIN { bm=-1; bn=-1; bp=-1; bs=-1; bb=-1; best="" }
    /^v[0-9]+\.[0-9]+\.[0-9]+((-STABLE)|(-beta\.[0-9]+))?$/ {
        s = $0
        sub(/^v/, "", s)
        is_stable = 1
        beta_num = 0
        if (index(s, "-beta.") > 0) {
            is_stable = 0
            split(s, parts, "-beta\\.")
            ver = parts[1]
            beta_num = parts[2] + 0
        } else {
            sub(/-STABLE$/, "", s)
            ver = s
        }
        split(ver, a, ".")
        m = a[1] + 0; n = a[2] + 0; p = a[3] + 0
        if (m > bm ||
            (m == bm && n > bn) ||
            (m == bm && n == bn && p > bp) ||
            (m == bm && n == bn && p == bp && is_stable > bs) ||
            (m == bm && n == bn && p == bp && is_stable == bs && beta_num > bb)) {
            bm = m; bn = n; bp = p; bs = is_stable; bb = beta_num; best = $0
        }
    }
    END { if (best != "") print best }
    '
}

emit_resolved_tag() {
    TAG_IN="$1"
    case "$TAG_IN" in
        *-beta.*)
            BETA_CLEAN="${TAG_IN#v}"
            TARGET_BASE="${BETA_CLEAN%%-beta.*}"
            if [ -n "$SHORT_SHA" ] && [ "$SHORT_SHA" != "nogit" ]; then
                BETA_VER="${BETA_CLEAN}+${SHORT_SHA}"
            else
                BETA_VER="${BETA_CLEAN}"
            fi
            case "$FORMAT" in
                tag)     printf '%s\n' "$TAG_IN" ;;
                base)    printf '%s\n' "$TARGET_BASE" ;;
                version) printf '%s\n' "$BETA_VER" ;;
            esac
            ;;
        *)
            TARGET_BASE="${TAG_IN#v}"
            TARGET_BASE="${TARGET_BASE%-STABLE}"
            case "$FORMAT" in
                tag)     printf 'v%s\n' "$TARGET_BASE" ;;
                base)    printf '%s\n' "$TARGET_BASE" ;;
                version) printf '%s-STABLE\n' "$TARGET_BASE" ;;
            esac
            ;;
    esac
}

if command -v git >/dev/null 2>&1 && git -C "$REPO_DIR" rev-parse --is-inside-work-tree >/dev/null 2>&1; then
    IN_GIT="1"

    if [ "$SYNC_TAGS" = "1" ] || { [ "$SYNC_TAGS" = "auto" ] && [ "$MODE" = "auto" ]; }; then
        if [ "${TERMPRISM_NO_GIT_SYNC:-0}" != "1" ] && [ -z "${CI:-}" ]; then
            REMOTE_NAME=""
            if git -C "$REPO_DIR" remote get-url origin >/dev/null 2>&1; then
                REMOTE_NAME="origin"
            else
                REMOTE_NAME="$(git -C "$REPO_DIR" remote 2>/dev/null | head -n 1 || true)"
            fi
            if [ -n "$REMOTE_NAME" ]; then
                if command -v timeout >/dev/null 2>&1; then
                    GIT_TERMINAL_PROMPT=0 timeout 4s git -C "$REPO_DIR" fetch "$REMOTE_NAME" --tags --force --quiet >/dev/null 2>&1 || true
                else
                    GIT_TERMINAL_PROMPT=0 git -C "$REPO_DIR" fetch "$REMOTE_NAME" --tags --force --quiet >/dev/null 2>&1 || true
                fi
            fi
        fi
    fi

    SHORT_SHA="$(git -C "$REPO_DIR" rev-parse --short=7 HEAD 2>/dev/null || echo "nogit")"
    DIRTY="$(git -C "$REPO_DIR" -c core.fileMode=false status --porcelain --untracked-files=no 2>/dev/null || true)"

    if [ "$MODE" = "auto" ]; then
        HEAD_TAGS="$(git -C "$REPO_DIR" tag --points-at HEAD 'v[0-9]*.[0-9]*.[0-9]*' 2>/dev/null || true)"
        if [ -n "$HEAD_TAGS" ]; then
            HEAD_STABLE_TAG="$(printf '%s\n' "$HEAD_TAGS" | pick_highest_stable_tag)"
            HEAD_BETA_TAG="$(printf '%s\n' "$HEAD_TAGS" | pick_highest_beta_tag)"
            if [ -n "$HEAD_STABLE_TAG" ]; then
                emit_resolved_tag "$HEAD_STABLE_TAG"
                exit 0
            fi
            if [ -n "$HEAD_BETA_TAG" ]; then
                emit_resolved_tag "$HEAD_BETA_TAG"
                exit 0
            fi
        fi

        LAST_ANY_TAG="$(git -C "$REPO_DIR" tag -l 'v[0-9]*.[0-9]*.[0-9]*' 2>/dev/null | pick_highest_any_tag)"
        if [ -n "$LAST_ANY_TAG" ]; then
            emit_resolved_tag "$LAST_ANY_TAG"
            exit 0
        fi
    fi

    LAST_TAG="$(git -C "$REPO_DIR" tag -l 'v[0-9]*.[0-9]*.[0-9]*' 2>/dev/null | pick_highest_stable_tag)"

    if [ -n "$LAST_TAG" ]; then
        BASE_VER="${LAST_TAG#v}"
        BASE_VER="${BASE_VER%-STABLE}"
        COMMITS="$(git -C "$REPO_DIR" rev-list "${LAST_TAG}..HEAD" --count 2>/dev/null || echo 0)"
    else
        COMMITS="$(git -C "$REPO_DIR" rev-list HEAD --count 2>/dev/null || echo 1)"
    fi
fi

MAJ="${BASE_VER%%.*}"
REST="${BASE_VER#*.}"
MIN="${REST%%.*}"
PAT="${REST#*.}"

case "$BUMP" in
    major)
        NEXT_MAJ=$((MAJ + 1))
        NEXT_MIN=0
        NEXT_PAT=0
        ;;
    minor)
        NEXT_MAJ="$MAJ"
        NEXT_MIN=$((MIN + 1))
        NEXT_PAT=0
        ;;
    *)
        NEXT_MAJ="$MAJ"
        NEXT_MIN="$MIN"
        NEXT_PAT=$((PAT + 1))
        ;;
esac

if [ "$MODE" = "release" ]; then
    if [ "$FORCE_BUMP" = "0" ] && [ "$IN_GIT" = "1" ] && [ -n "$LAST_TAG" ] && [ "$COMMITS" -eq 0 ] && [ -z "$DIRTY" ] && [ "$BUMP" = "patch" ]; then
        TARGET_BASE="${MAJ}.${MIN}.${PAT}"
    else
        TARGET_BASE="${NEXT_MAJ}.${NEXT_MIN}.${NEXT_PAT}"
    fi

    if [ "$IN_GIT" = "1" ] && [ "$FORCE_BUMP" = "1" ]; then
        C_MAJ="${TARGET_BASE%%.*}"
        C_REST="${TARGET_BASE#*.}"
        C_MIN="${C_REST%%.*}"
        C_PAT="${C_REST#*.}"
        while git -C "$REPO_DIR" rev-parse -q --verify "refs/tags/v${C_MAJ}.${C_MIN}.${C_PAT}" >/dev/null 2>&1 || \
              git -C "$REPO_DIR" rev-parse -q --verify "refs/tags/v${C_MAJ}.${C_MIN}.${C_PAT}-STABLE" >/dev/null 2>&1; do
            C_PAT=$((C_PAT + 1))
        done
        TARGET_BASE="${C_MAJ}.${C_MIN}.${C_PAT}"
    fi

    case "$FORMAT" in
        tag)     printf 'v%s\n' "$TARGET_BASE" ;;
        base)    printf '%s\n' "$TARGET_BASE" ;;
        version) printf '%s-STABLE\n' "$TARGET_BASE" ;;
    esac
    exit 0
fi

# Beta / development channel
TARGET_BASE="${NEXT_MAJ}.${NEXT_MIN}.${NEXT_PAT}"

if [ -n "$RUN_ID" ]; then
    BETA_TAG="v${TARGET_BASE}-beta.${RUN_ID}"
    if [ -n "$SHORT_SHA" ] && [ "$SHORT_SHA" != "nogit" ]; then
        BETA_VER="${TARGET_BASE}-beta.${RUN_ID}+${SHORT_SHA}"
    else
        BETA_VER="${TARGET_BASE}-beta.${RUN_ID}"
    fi
else
    STAMP="$(date -u +%Y%m%d%H%M%S 2>/dev/null || echo dev)"
    BETA_TAG="v${TARGET_BASE}-beta.${COMMITS}"
    if [ "$IN_GIT" = "1" ]; then
        if [ -n "${CI:-}" ]; then
            BETA_VER="${TARGET_BASE}-beta.${COMMITS}+${SHORT_SHA}"
        else
            BETA_VER="${TARGET_BASE}-beta.${COMMITS}+${SHORT_SHA}.${STAMP}"
        fi
    else
        BETA_VER="${TARGET_BASE}-beta.${STAMP}"
    fi
fi

case "$FORMAT" in
    tag)     printf '%s\n' "$BETA_TAG" ;;
    base)    printf '%s\n' "$TARGET_BASE" ;;
    version) printf '%s\n' "$BETA_VER" ;;
esac

