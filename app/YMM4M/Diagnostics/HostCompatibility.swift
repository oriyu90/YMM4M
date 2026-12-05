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

    /// Non-blocking notice for the host-level audio prerequisite.
    ///
    /// YMM4 imports audio files through Windows Media Foundation. Wine serves
    /// those demuxers from `winegstreamer`, which needs the official GStreamer
    /// framework; without it every audio item decodes to silence and an export
    /// still "succeeds" with a -91 dB AAC track (measured on 2026-12-05).
    /// Returning a notice keeps that silent failure from looking like success.
    /// The check is a plain path test so it can be exercised without the
    /// framework installed.
    public static func silentAudioNotice(
        frameworkAvailable: Bool = FileManager.default.fileExists(atPath: gstreamerFrameworkPath),
        language: CoreLanguage = .current
    ) -> String? {
        guard !frameworkAvailable else { return nil }
        switch language {
        case .japanese:
            return "注意: GStreamer ランタイム（\(gstreamerFrameworkPath)）が見つかりません。この状態では音声ファイルを取り込んでも無音になり、書き出したMP4の音声も無音（-91 dB）になります。音声を使う場合は公式GStreamer（universal版）を導入してください。"
        case .english:
            return "Note: the GStreamer runtime (\(gstreamerFrameworkPath)) was not found. Audio files imported without it decode to silence, and exported MP4 audio is silent (-91 dB). Install the official GStreamer runtime (universal build) to use audio."
        }
    }
}
