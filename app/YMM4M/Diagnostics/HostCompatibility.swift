import Foundation

/// Host-OS support surface for YMM4M.
///
/// YMM4M is validated on macOS 26 (Tahoe) and macOS 27 on Apple Silicon:
/// `Package.swift` targets `.macOS("26.0")` and `Info.plist` sets
/// `LSMinimumSystemVersion` 26.0, so older systems are refused at launch.
/// A *newer* major release is not refused — Apple has continued changing
/// Intel-translation handling after the 26 series (macOS 27.0 in particular
/// removes the installed Rosetta runtime during the OS upgrade) — but it must
/// never boot silently as if it were validated. `untestedOSNotice` returns a
/// short bilingual notice for any host outside the validated majors, and nil
/// on a validated surface, so the UI can inform without blocking.
public enum HostCompatibility {
    public static let validatedMajorOSVersions: Set<Int> = [26, 27]

    public static func untestedOSNotice(
        osVersion: OperatingSystemVersion = ProcessInfo.processInfo.operatingSystemVersion,
        language: CoreLanguage = .current
    ) -> String? {
        guard !validatedMajorOSVersions.contains(osVersion.majorVersion) else { return nil }
        switch language {
        case .japanese:
            return "注意: このmacOS \(osVersion.majorVersion) はYMM4Mの動作検証対象外です（検証対象はmacOS 26/27）。Rosettaの扱いが変わっている可能性があり、互換環境の新規構築はmacOS 26または27のMacで行うことを推奨します。"
        case .english:
            return "Note: macOS \(osVersion.majorVersion) is outside YMM4M's validated surface (macOS 26/27). Rosetta behavior may have changed; building the compatibility environment on a macOS 26 or 27 Mac is recommended."
        }
    }

    /// Location of the official GStreamer runtime that Wine's Media Foundation
    /// backend (`winegstreamer`) links against.
    public static let gstreamerFrameworkPath = "/Library/Frameworks/GStreamer.framework"

    /// Dylibs a YMM4M runtime must ship inside
    /// `<runtimeRoot>/lib/wine/x86_64-unix/qa-gstreamer-libs/` for the bundled
    /// GStreamer integration to count as present: the core libraries
    /// `winegstreamer.so` links against, plus the WAV demuxer plugin whose
    /// absence caused the silent-WAV export. Checking a fixed set keeps the
    /// detection meaningful without scanning the whole directory.
    public static let bundledGStreamerRequiredLibraries: [String] = [
        "libgstreamer-1.0.0.dylib",
        "libglib-2.0.0.dylib",
        "libgobject-2.0.0.dylib",
        "libgstbase-1.0.0.dylib",
        "libgstaudio-1.0.0.dylib",
        "libgstvideo-1.0.0.dylib",
        "libgsttag-1.0.0.dylib",
        "libintl.8.dylib",
        "libgstwavparse.dylib",
    ]

    /// True when the YMM4M runtime at `runtimeRoot` bundles the GStreamer
    /// libraries `winegstreamer` needs (runtime patchset6 and later). Returns
    /// false for an empty or missing root, so the launch notice logic falls
    /// back to the system-framework check.
    public static func bundledGStreamerAvailable(runtimeRoot: String) -> Bool {
        guard !runtimeRoot.isEmpty else { return false }
        let dir = URL(fileURLWithPath: runtimeRoot, isDirectory: true)
            .appendingPathComponent("lib/wine/x86_64-unix/qa-gstreamer-libs")
        var isDirectory: ObjCBool = false
        guard FileManager.default.fileExists(atPath: dir.path, isDirectory: &isDirectory),
              isDirectory.boolValue else { return false }
        return bundledGStreamerRequiredLibraries.allSatisfy {
            FileManager.default.fileExists(atPath: dir.appendingPathComponent($0).path)
        }
    }

    /// Non-blocking notice for a known WAV import risk. The standard-path
    /// check does not establish decoder health or detect private runtimes.
    /// In the 4.57.0.1 Standard A/B, WAV was silent without GStreamer while
    /// the same source encoded as MP3 produced non-silent output.
    ///
    /// A runtime that bundles the GStreamer libraries (patchset6+) is a valid
    /// substitute for the system framework, so `bundledGStreamerAvailable`
    /// suppresses the notice the same way `frameworkAvailable` does. The
    /// default arguments keep the previous behaviour: callers that pass
    /// nothing get the system-path check only.
    public static func silentAudioNotice(
        frameworkAvailable: Bool = FileManager.default.fileExists(atPath: gstreamerFrameworkPath),
        bundledGStreamerAvailable: Bool = false,
        language: CoreLanguage = .current
    ) -> String? {
        guard !frameworkAvailable, !bundledGStreamerAvailable else { return nil }
        switch language {
        case .japanese:
            return "注意: 標準の場所（\(gstreamerFrameworkPath)）に GStreamer が見つかりません。WAV を使うと書き出しが無音になることがあります。短い書き出しで音声を確認してください。検証した MP3 はこの環境でも有音でした。"
        case .english:
            return "Note: GStreamer was not found at its standard path (\(gstreamerFrameworkPath)). WAV audio may be silent in exports. Check the audio in a short test export. The tested MP3 produced sound without this framework."
        }
    }
}
