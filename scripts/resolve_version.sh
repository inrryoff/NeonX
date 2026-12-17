#!/bin/sh
# Termprism dynamic SemVer resolver (zero reliance on version.txt)

set -eu

MODE="beta"
BUMP="patch"
FORMAT="version"
RUN_ID=""
FORCE_BUMP="0"
FALLBACK_BASE="2.3.0"

for arg in "$@"; do
    case "$arg" in
        --mode=*)   MODE="${arg#*=}" ;;
        --bump=*)   BUMP="${arg#*=}" ;;
        --run-id=*) RUN_ID="${arg#*=}" ;;
        --tag)      FORMAT="tag" ;;
        --base)     FORMAT="base" ;;
        --version)  FORMAT="version" ;;
        --always-bump) FORCE_BUMP="1" ;;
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
BASE_VER="$FALLBACK_BASE"
COMMITS="0"
SHORT_SHA=""
DIRTY=""

if command -v git >/dev/null 2>&1 && git -C "$REPO_DIR" rev-parse --is-inside-work-tree >/dev/null 2>&1; then
    IN_GIT="1"
    LAST_TAG="$(git -C "$REPO_DIR" tag -l 'v[0-9]*.[0-9]*.[0-9]*' 2>/dev/null | \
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
        ')"

    if [ -n "$LAST_TAG" ]; then
        BASE_VER="${LAST_TAG#v}"
        BASE_VER="${BASE_VER%-STABLE}"
        COMMITS="$(git -C "$REPO_DIR" rev-list "${LAST_TAG}..HEAD" --count 2>/dev/null || echo 0)"
    else
        COMMITS="$(git -C "$REPO_DIR" rev-list HEAD --count 2>/dev/null || echo 1)"
    fi

    SHORT_SHA="$(git -C "$REPO_DIR" rev-parse --short=7 HEAD 2>/dev/null || echo "nogit")"
    DIRTY="$(git -C "$REPO_DIR" -c core.fileMode=false status --porcelain --untracked-files=no -- ':!version.txt' 2>/dev/null || true)"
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
    if [ -n "$SHORT_SHA" ]; then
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
