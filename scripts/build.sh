#!/usr/bin/env bash
set -Eeuo pipefail

PROJECT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd -P)"
EXTRA_ROOT="$(cd -- "$PROJECT_DIR/.." && pwd -P)"
WORKSPACE_SCRIPT="$EXTRA_ROOT/scripts/workspace.sh"

if [[ -n "${PLAINROOT_BILLIARDS_BUILD_DIR:-}" ]]; then
  case "$PLAINROOT_BILLIARDS_BUILD_DIR" in
    */plainroot-billiards)
      PLAINROOT_CONSUMERS_EXTRA_BUILD_ROOT="${PLAINROOT_BILLIARDS_BUILD_DIR%/plainroot-billiards}"
      export PLAINROOT_CONSUMERS_EXTRA_BUILD_ROOT
      ;;
    *)
      printf 'error: PLAINROOT_BILLIARDS_BUILD_DIR must end in /plainroot-billiards\n' >&2
      exit 2
      ;;
  esac
fi

[[ -x "$WORKSPACE_SCRIPT" ]] || {
  printf 'error: Extra consumers workspace script not found: %s\n' "$WORKSPACE_SCRIPT" >&2
  exit 1
}
exec "$WORKSPACE_SCRIPT" build-project plainroot-billiards
