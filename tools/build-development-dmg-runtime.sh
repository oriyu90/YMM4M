#!/bin/sh
# Package a built YMM4M.app together with a bundled Wine/DXMT runtime into a
# development-only DMG.
#
#   tools/build-development-dmg-runtime.sh \
#       /absolute/path/YMM4M.app /absolute/path/runtime-store /absolute/path/output.dmg
#
# The runtime store must follow the app's versioned layout
# (`versions/<profile>` + atomic `current` symlink), e.g.
# YMM4M-mac27-work/runtime-store. The *active* version directory (what
# `current` points at) is copied byte-for-byte into
# YMM4M.app/Contents/Resources/RuntimeStore/ and the copy is verified against
# the source with a full SHA-256 tree comparison before and after signing, so
# the bundled runtime is provably unmodified.
#
# The app bundle is re-sealed with the same explicit ad-hoc signature as
# tools/build-app.sh (`codesign --force --deep --sign -`). Loose dylibs under
# Contents/Resources are sealed as resources by --deep and are not re-signed,
# which the post-sign hash comparison also asserts.
#
# This is the runtime-bundled counterpart of tools/build-development-dmg.sh.
# Unlike tools/build-release-dmg.sh (runtime-free EXTERNAL_ONLY release
# image), the image produced here is FOR LOCAL DEVELOPMENT EVALUATION ONLY:
# ad-hoc signed, not notarized, not release-ready, and not for redistribution.
# Bundling a prebuilt Wine/DXMT runtime is explicitly listed as a pre-release
# gate in COMMON_RULES.md / LICENSE_MATRIX.md / THIRD_PARTY_NOTICES.md; the
# generated RUNTIME-NOTICES.txt records the bundled components and defers the
# full inventory and the distribution decision to the final release audit.
# A generated READ-ME-FIRST.txt documents how a developer selects the bundled
# runtime and the known issues at build time.
set -eu

if [ "$#" -ne 3 ]; then
    echo "usage: $0 /absolute/path/YMM4M.app /absolute/path/runtime-store /absolute/path/output.dmg" >&2
    exit 2
fi

app=$1
store=$2
destination=$3
repository_root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)

case "$app" in
    /*.app) ;;
    *) echo "app path must be absolute and end in .app" >&2; exit 2 ;;
esac
case "$store" in
    /*) ;;
    *) echo "runtime store path must be absolute" >&2; exit 2 ;;
esac
case "$destination" in
    /*.dmg) ;;
    *) echo "DMG destination must be absolute and end in .dmg" >&2; exit 2 ;;
esac

[ -d "$app" ] || { echo "app bundle does not exist: $app" >&2; exit 2; }
[ -d "$store" ] || { echo "runtime store does not exist: $store" >&2; exit 2; }
[ ! -e "$destination" ] || {
    echo "refusing to overwrite existing DMG: $destination" >&2
    exit 2
}
[ "$(lipo -archs "$app/Contents/MacOS/YMM4M")" = arm64 ] || {
    echo "development app must be ARM64" >&2
    exit 2
}

version=$(/usr/bin/plutil -extract CFBundleShortVersionString raw -o - \
    "$app/Contents/Info.plist")
build=$(/usr/bin/plutil -extract CFBundleVersion raw -o - "$app/Contents/Info.plist")

# Resolve the store's active version directory (relative or absolute symlink).
current_link="$store/current"
[ -L "$current_link" ] || { echo "runtime store has no current symlink: $store" >&2; exit 2; }
current_target=$(readlink "$current_link")
case "$current_target" in
    /*) version_dir=$current_target ;;
    *) version_dir=$(CDPATH= cd -- "$store/$(dirname -- "$current_target")" && pwd)/$(basename -- "$current_target") ;;
esac
[ -f "$version_dir/ymm4m-runtime.json" ] || {
    echo "active runtime version has no ymm4m-runtime.json: $version_dir" >&2
    exit 2
}
[ -x "$version_dir/bin/wine" ] || {
    echo "active runtime version has no bin/wine: $version_dir" >&2
    exit 2
}
profile=$(basename -- "$version_dir")

# Deterministic SHA-256 listing of every regular file below a directory,
# relative to that directory.
hash_tree() {
    (cd "$1" && find . -type f -print0 | sort -z | xargs -0 shasum -a 256)
}

# Deterministic listing of symlinks with their targets.
link_tree() {
    (cd "$1" && find . -type l | sort | while IFS= read -r link; do
        printf '%s -> %s\n' "$link" "$(readlink "$link")"
    done)
}

staging_root=$(mktemp -d "${TMPDIR:-/private/tmp}/ymm4m-development-runtime-dmg.XXXXXX")
trap 'rm -rf -- "$staging_root"' EXIT HUP INT TERM

echo "[1/6] copying app bundle"
cp -R "$app" "$staging_root/YMM4M.app"

echo "[2/6] bundling runtime $profile (unmodified copy)"
runtime_bundle="$staging_root/YMM4M.app/Contents/Resources/RuntimeStore"
mkdir -p "$runtime_bundle/versions"
ditto "$version_dir" "$runtime_bundle/versions/$profile"
ln -s "versions/$profile" "$runtime_bundle/current"

echo "[3/6] verifying bundled runtime byte-identity (pre-sign)"
hash_tree "$version_dir" > "$staging_root/hashes-source.txt"
hash_tree "$runtime_bundle/versions/$profile" > "$staging_root/hashes-bundled.txt"
link_tree "$version_dir" > "$staging_root/links-source.txt"
link_tree "$runtime_bundle/versions/$profile" > "$staging_root/links-bundled.txt"
if ! cmp -s "$staging_root/hashes-source.txt" "$staging_root/hashes-bundled.txt"; then
    echo "bundled runtime file hashes differ from the source store" >&2
    diff "$staging_root/hashes-source.txt" "$staging_root/hashes-bundled.txt" | head >&2 || true
    exit 2
fi
if ! cmp -s "$staging_root/links-source.txt" "$staging_root/links-bundled.txt"; then
    echo "bundled runtime symlinks differ from the source store" >&2
    exit 2
fi
bundled_files=$(grep -c . "$staging_root/hashes-bundled.txt")
bundled_bytes=$(du -sk "$runtime_bundle/versions/$profile" | cut -f1)

echo "[4/6] re-signing app bundle (explicit ad-hoc)"
codesign --force --deep --sign - "$staging_root/YMM4M.app"
codesign --verify --deep --strict "$staging_root/YMM4M.app"
signature=$(codesign -d --verbose=4 "$staging_root/YMM4M.app" 2>&1)
printf '%s\n' "$signature" | grep -q '^Signature=adhoc$' || {
    echo "re-signed app is not ad-hoc" >&2
    exit 2
}
printf '%s\n' "$signature" | grep -q '^TeamIdentifier=not set$' || {
    echo "refusing an identity-signed app in the development DMG" >&2
    exit 2
}

echo "[5/6] verifying bundled runtime byte-identity (post-sign)"
hash_tree "$runtime_bundle/versions/$profile" > "$staging_root/hashes-signed.txt"
if ! cmp -s "$staging_root/hashes-bundled.txt" "$staging_root/hashes-signed.txt"; then
    echo "signing modified bundled runtime files" >&2
    diff "$staging_root/hashes-bundled.txt" "$staging_root/hashes-signed.txt" | head >&2 || true
    exit 2
fi

echo "[6/6] staging DMG contents"
# The DMG root is a dedicated subdirectory so the verification listings above
# stay out of the image.
dmg_root="$staging_root/dmg"
mkdir -p "$dmg_root"
mv "$staging_root/YMM4M.app" "$dmg_root/YMM4M.app"
ln -s /Applications "$dmg_root/Applications"
install -m 0644 "$repository_root/LICENSE" "$dmg_root/LICENSE.txt"
install -m 0644 "$repository_root/docs/MAC_SETUP.md" \
    "$dmg_root/MACでYMM4を開く手順.md"

cat > "$dmg_root/READ-ME-FIRST.txt" <<README
YMM4M $version development (build $build) — runtime-bundled development image, 2026-12-07

This disk image is for LOCAL DEVELOPMENT EVALUATION ONLY.
このディスクイメージはローカル開発評価専用です。再配布しないでください。

- The app carries only an explicit ad-hoc signature (TeamIdentifier not set).
  It is not signed with Developer ID and is not notarized. Gatekeeper rejects
  quarantined copies by design (see MACでYMM4を開く手順.md for opening it).
- This image BUNDLES the compatibility runtime
  $profile
  (Wine 11.0 + patched DXMT + bundled GStreamer, copied unmodified from the
  workspace runtime store; $bundled_files files, ~$bundled_bytes MiB).
  YukkuriMovieMaker4 itself is NOT included — obtain it from its official
  source. YMM4M is unofficial and is not affiliated with or endorsed by the
  developer of YukkuriMovieMaker4.
- This is not a release-ready distribution. Bundling a prebuilt Wine/DXMT
  runtime is listed as a pre-release gate in the repository; the component
  inventory, corresponding-source obligations, and the distribution decision
  are deferred to the final release audit (see RUNTIME-NOTICES.txt).

How to select the bundled runtime（同梱ランタイムの選び方）:
1. Copy YMM4M.app to a writable folder. For the automatic bulk installer,
   first copy Contents/Resources/RuntimeStore to a writable location too
   (writing into the app bundle invalidates its ad-hoc signature).
2. Step 1「互換ランタイム」: choose the runtime version folder
   .../RuntimeStore/versions/$profile
   (the app verifies ymm4m-runtime.json and the recorded hashes itself), or
   the copied RuntimeStore folder's current directory.
3. Step 2「専用prefix」: choose an existing WPF-profiled prefix, or an empty
   folder for the bulk installer to create one. The prefix is not bundled.
4. Step 3: your official YMM4 ZIP / executable as usual. The bundled catalog
   requires runtime profile $profile.
Alternatively, launch the app from a terminal with YMM4M_RUNTIME set to the
runtime root. tools/run-ymm4.sh (headless) is unaffected by the notice below.

Known issues at build time（既知問題・2026-12-07 時点）:
- GUI File > Open project hangs (new, 2026-12-07): the "Loading project file"
  modal never completes (200+ s) for empty and VoiceItem projects alike, while
  headless --encode of the same files is fine. Root cause unidentified.
- GUI voice synthesis is broken for a structural reason: YMM4 4.57.0.1
  synthesises through the 32-bit YukkuriMovieMaker.Win32Service.exe, which
  crashes at Wine Mono x86 initialisation (WoW64 32->64 transition with an
  RWX frame). AquesTalk loads 0 engines.
- Save (Ctrl+S/menu) after dialogue Add does not respond; measured to share
  the WoW64/Mono root cause with the synthesis bridge crash.
- The GUI runtime-profile gate (catalog patchset6 vs host pin patchset5) that
  refused every catalog-classified executable was fixed at HEAD (commit
  b6a2f72) and is included in this build. Prefixes created under patchset5
  still record that profile in their binding, so selecting a patchset5-era
  prefix via its "current" path fails closed with a binding-mismatch message
  until it is re-setup; selecting the runtime version folder directly avoids
  the versioned-pair binding check. Headless launch via tools/run-ymm4.sh is
  unaffected.
- Missing Japanese glyphs in long lines are fixed at the export level by the
  d2d1 command-list fixup in this bundled runtime (headless-verified);
  GUI preview confirmation is blocked by the open-project hang above.
- An upstream Wine bug report (Bug 58197 draft) is prepared but its
  submission is pending user approval.
- Do not use this build with an irreplaceable project; work on an isolated
  copy.

See RUNTIME-NOTICES.txt for bundled third-party components.
README

cat > "$dmg_root/RUNTIME-NOTICES.txt" <<NOTICES
YMM4M $version development (build $build) — bundled runtime third-party notices
Generated by tools/build-development-dmg-runtime.sh on 2026-12-07.

This development image bundles the prebuilt compatibility runtime
$profile under YMM4M.app/Contents/Resources/RuntimeStore/.
The repository's THIRD_PARTY_NOTICES.md / LICENSE_MATRIX.md describe the
runtime-free EXTERNAL_ONLY release flow; this development-only image is an
explicit exception (user instruction 2026-12-07), pending the final release
audit. It is for local development evaluation only and must not be
redistributed. No rights in YukkuriMovieMaker4 are granted or implied; YMM4 is
not bundled.

Bundled components (main items):

| Component | Where | License (upstream terms) |
|---|---|---|
| Wine 11.0 (pinned source + YMM4M patches 0001-0005) | bin/, lib/wine/, share/wine/ | LGPL-2.1 (COPYING.LIB verified in the pinned Wine source) |
| DXMT e55ad281 (source-built with YMM4M patch 0001) | lib/dxmt/, wine .so/.dll overrides | LGPL-2.1-or-later (LICENSE verified in the pinned DXMT source) |
| GStreamer 1.28.2 libraries + 8 plugins | lib/wine/x86_64-unix/qa-gstreamer-libs/ (25 dylibs) | LGPL (GStreamer core/plugins upstream terms) |
| Wine Mono 10.4.1 | share/wine/mono/ | LGPL-2.1 / MPL and component licenses (Wine Mono upstream terms) |
| Wine Gecko | share/wine/gecko/ | MPL/GPL/LGPL tri-license (Wine Gecko upstream terms) |
| MoltenVK | lib/libMoltenVK.dylib | Apache-2.0 (upstream terms) |
| SDL2 | lib/libSDL2*.dylib | zlib license (upstream terms) |
| Support libraries (icu, gnutls, nettle, freetype, libpng, libxml2/xslt, brotli, zstd, zlib, libffi, p11-kit, libpcap, libMacportsLegacySupport, others) | lib/*.dylib | Various open-source licenses (upstream terms) |
| Wine-bundled fonts (tahoma, marlett, symbol, webdings, wingding replacements) | share/wine/fonts/ | Wine's own font implementations under Wine's license (LGPL-2.1); not Microsoft-distributed files |

Notes and unresolved obligations:
- The complete per-file component inventory, the exact upstream notice texts,
  and the corresponding-source / relink obligations for the bundled LGPL
  components are NOT finalised here. They are resolved at the final release
  audit gate (LEGAL-AUDIT-v1.0.x run per COMMON_RULES.md §1 and §9), which
  must be executed before any release that bundles a prebuilt Wine/DXMT
  runtime.
- The DXMT distribution decision (配布可否) is explicitly undecided until
  that audit (COMMON_RULES.md rule 5: DXMT is not treated as MIT). This image
  therefore remains development-only.
- The Wine/DXMT patches (patches/0001-0005) are YMM4M-authored diffs over
  LGPL-2.1-or-later projects; the modified sources are reconstructed from the
  pinned upstream inputs recorded in runtime/bootstrap.lock.json.
NOTICES

mkdir -p "$(dirname -- "$destination")"
hdiutil create \
    -srcfolder "$dmg_root" \
    -volname "YMM4M $version development runtime" \
    -format UDZO \
    -nospotlight \
    -noanyowners \
    "$destination" >/dev/null
hdiutil verify "$destination" >/dev/null

echo "runtime: $profile ($bundled_files files, ${bundled_bytes}KiB)"
echo "bundle: $version / build $build"
shasum -a 256 "$destination"
echo "$destination"
