#!/bin/sh
set -eu

: "${YMM4M_WINE:?Set YMM4M_WINE to the validated Wine executable}"
: "${YMM4M_PREFIX:?Set YMM4M_PREFIX to the dedicated prefix}"
: "${YMM4M_EXE:?Set YMM4M_EXE to YukkuriMovieMaker.exe}"

test -f "$YMM4M_EXE" || { echo "YMM4 executable not found" >&2; exit 2; }
test -x "$YMM4M_WINE" || { echo "validated Wine executable not found" >&2; exit 2; }
test -d "$YMM4M_PREFIX" || { echo "dedicated Wine prefix not found" >&2; exit 2; }

prefix_path=$(CDPATH= cd -- "$YMM4M_PREFIX" && pwd -P)
home_path=$(CDPATH= cd -- "${HOME:?HOME is required}" && pwd -P)
case "$prefix_path" in
    /|"$home_path") echo "unsafe Wine prefix" >&2; exit 2 ;;
esac

runtime_root=$(CDPATH= cd -- "$(dirname "$YMM4M_WINE")/.." && pwd -P)
# Quiet by default; export YMM4M_WINEDEBUG for verbose tracing during debugging.
debug_channels=${YMM4M_WINEDEBUG:--all}

# Runtimes that bundle GStreamer for winegstreamer (patchset6 and later) ship
# the dylibs plus the eight needed plugins in qa-gstreamer-libs, reachable via
# an @loader_path rpath added to winegstreamer.so. Only point GStreamer at that
# directory when it exists, and keep the registry scan in-process so no helper
# outside the runtime is needed. The environment allowlist below is duplicated
# across the two exec branches on purpose; keep them in sync.
bundled_gst_dir="$runtime_root/lib/wine/x86_64-unix/qa-gstreamer-libs"
if [ -d "$bundled_gst_dir" ]; then
    exec /usr/bin/env -i \
        HOME="$HOME" \
        USER="${USER:-}" \
        LOGNAME="${LOGNAME:-}" \
        TMPDIR="${TMPDIR:-/tmp}" \
        LANG="${LANG:-C.UTF-8}" \
        LC_ALL="${LC_ALL:-}" \
        LC_CTYPE="${LC_CTYPE:-}" \
        PATH="/usr/bin:/bin:/usr/sbin:/sbin" \
        WINEPREFIX="$prefix_path" \
        WINEDEBUG="$debug_channels" \
        WINEDLLPATH="$runtime_root/lib/wine:$runtime_root/lib/dxmt" \
        WINEDLLOVERRIDES="d3d10core,d3d11,dxgi,winemetal,d2d1,dwrite=b" \
        GST_PLUGIN_SYSTEM_PATH_1_0="$bundled_gst_dir" \
        GST_REGISTRY_FORK=no \
        /usr/bin/arch -x86_64 "$YMM4M_WINE" "$YMM4M_EXE" "$@"
fi

exec /usr/bin/env -i \
    HOME="$HOME" \
    USER="${USER:-}" \
    LOGNAME="${LOGNAME:-}" \
    TMPDIR="${TMPDIR:-/tmp}" \
    LANG="${LANG:-C.UTF-8}" \
    LC_ALL="${LC_ALL:-}" \
    LC_CTYPE="${LC_CTYPE:-}" \
    PATH="/usr/bin:/bin:/usr/sbin:/sbin" \
    WINEPREFIX="$prefix_path" \
    WINEDEBUG="$debug_channels" \
    WINEDLLPATH="$runtime_root/lib/wine:$runtime_root/lib/dxmt" \
    WINEDLLOVERRIDES="d3d10core,d3d11,dxgi,winemetal,d2d1,dwrite=b" \
    /usr/bin/arch -x86_64 "$YMM4M_WINE" "$YMM4M_EXE" "$@"
