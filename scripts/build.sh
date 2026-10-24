#!/usr/bin/env bash
set -Eeuo pipefail

PROJECT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd -P)"
if [[ -f "$PROJECT_DIR/../scripts/workspace.sh" ]]; then
  DEFAULT_DESKTOP_DIR="$(cd -- "$PROJECT_DIR/.." && pwd -P)"
else
  DEFAULT_DESKTOP_DIR="$(cd -- "$PROJECT_DIR/../plainroot-desktop" && pwd -P)"
fi
DESKTOP_DIR="${PLAINROOT_DESKTOP_ROOT:-$DEFAULT_DESKTOP_DIR}"
WORKSPACE_SCRIPT="$DESKTOP_DIR/scripts/workspace.sh"
BUILD_DIR="${PLAINROOT_BILLIARDS_BUILD_DIR:-$DESKTOP_DIR/build/plainroot-billiards}"

if [[ ! -x "$WORKSPACE_SCRIPT" ]]; then
  printf 'error: PlainrootDE workspace script not found: %s\n' "$WORKSPACE_SCRIPT" >&2
  exit 1
fi

# Ensure shared libraries have build-tree package metadata before configuring.
"$WORKSPACE_SCRIPT" build-if-needed

shopt -s nullglob
pkgconfig_dirs=("$DESKTOP_DIR"/build/plainroot-*/meson-uninstalled)
if ((${#pkgconfig_dirs[@]} == 0)); then
  printf 'error: no PlainrootDE uninstalled package metadata found under %s/build\n' \
    "$DESKTOP_DIR" >&2
  exit 1
fi
pkgconfig_path="$(IFS=:; printf '%s' "${pkgconfig_dirs[*]}")"
export PKG_CONFIG_PATH="$pkgconfig_path"

meson_args=(
  --prefix /usr
  --buildtype "${PLAINROOT_BUILD_TYPE:-debugoptimized}"
  --pkg-config-path "$pkgconfig_path"
)
if [[ -f "$BUILD_DIR/meson-private/coredata.dat" ]]; then
  if [[ -f "$BUILD_DIR/build.ninja" ]]; then
    meson configure "$BUILD_DIR" --clearcache "${meson_args[@]}"
  else
    meson setup --reconfigure "$BUILD_DIR" "$PROJECT_DIR" "${meson_args[@]}"
  fi
else
  meson setup "$BUILD_DIR" "$PROJECT_DIR" "${meson_args[@]}"
fi
meson compile -C "$BUILD_DIR" -j "${PLAINROOT_BUILD_JOBS:-8}"

dependency_info="$(meson introspect --dependencies "$BUILD_DIR")"
for dependency_pair in \
  plainroot-toolkit:plainroot-toolkit \
  plainroot-toolkit-lua:plainroot-toolkit \
  plainroot-ui:plainroot-ui \
  plainroot-state:plainroot-state \
  plainroot-validation:plainroot-validation \
  plainroot-core:plainroot-core \
  plainroot-i18n:plainroot-i18n; do
  dependency="${dependency_pair%%:*}"
  build_project="${dependency_pair#*:}"
  build_path="$DESKTOP_DIR/build/$build_project"
  if ! grep -Fq "$build_path/" <<<"$dependency_info"; then
    printf 'error: billiards did not resolve %s from the workspace build at %s\n' \
      "$dependency" "$build_path" >&2
    exit 1
  fi
done
