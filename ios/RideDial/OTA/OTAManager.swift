import Combine
import CryptoKit
import Foundation

/// Downloads a firmware binary from a configurable URL and streams it to
/// the device via the OTA Control + OTA Data characteristics
/// (BLE_PROTOCOL.md §3.9).
///
/// Flow: download to a temp file (progress published) -> SHA-256 the file
/// -> write `{"action":"begin", sizeBytes, sha256, version}` to OTA
/// Control -> stream the file in `maximumWriteLength`-sized chunks to OTA
/// Data (`.withoutResponse`, back-to-back, per protocol) -> wait for the
/// device's `{"status":"receiving"|"verifying"|"success"|"error"}` notify
/// (surfaced by `RideDialBLEManager.otaProgress`, wired via `observe(_:)`)
/// -> once verification succeeds the device commits and reboots itself;
/// `abort()` is available if the user cancels mid-transfer.
///
/// Threading: the backing `URLSession` is created with
/// `delegateQueue: .main`, so every `URLSessionDownloadDelegate` callback
/// below already runs on the main thread and mutates `@Published var
/// phase` directly. `startUpdate`'s own `Task { }` body performs several
/// `await`s (network download completion, a pacing `Task.sleep` between
/// OTA Data chunks); this class is deliberately a plain
/// (non-actor-isolated) `ObservableObject` — so it can be constructed
/// from `RideDialApp.init()`, which is not `@MainActor`-isolated — so
/// those specific post-`await` mutations are wrapped in
/// `MainActor.run { }` rather than relying on class-level `@MainActor`.
final class OTAManager: NSObject, ObservableObject {
    enum Phase: Equatable {
        case idle
        case downloading(progress: Double)
        case transferring(progress: Double)
        case awaitingDeviceVerification
        case success(version: String)
        case failed(String)
    }

    @Published private(set) var phase: Phase = .idle

    private weak var bleManager: RideDialBLEManager?
    private lazy var session = URLSession(configuration: .default, delegate: self, delegateQueue: .main)
    private var downloadContinuation: CheckedContinuation<URL, Error>?
    private var otaResultCancellable: AnyCancellable?

    init(bleManager: RideDialBLEManager) {
        self.bleManager = bleManager
    }

    /// Kicks off download -> begin -> transfer. `firmwareURL`/`version`
    /// typically come from `SettingsStore.otaFirmwareURLString` or a
    /// future release-check API.
    func startUpdate(firmwareURL: URL, version: String) {
        guard let bleManager else { return }
        phase = .downloading(progress: 0)
        Task { [weak self] in
            guard let self else { return }
            do {
                let localURL = try await self.download(from: firmwareURL)
                let (data, sha256Hex) = try Self.readAndHash(localURL)
                await MainActor.run { self.phase = .transferring(progress: 0) }
                bleManager.writeOTAControl(.begin(sizeBytes: data.count, sha256: sha256Hex, version: version))
                try await self.transfer(data, using: bleManager)
                await MainActor.run { self.phase = .awaitingDeviceVerification }
            } catch {
                let message = error.localizedDescription
                await MainActor.run { self.phase = .failed(message) }
            }
        }
    }

    func abort() {
        bleManager?.writeOTAControl(.abort)
        phase = .idle
    }

    /// Wire this up once at app start (see RideDialApp.swift) so `phase`
    /// tracks the device's receiving/verifying/success/error
    /// notifications published on `RideDialBLEManager.$otaProgress`.
    func observe(_ publisher: Published<OTAControlResponse?>.Publisher) {
        otaResultCancellable = publisher
            .compactMap { $0 }
            .sink { [weak self] response in self?.apply(response) }
    }

    private func apply(_ response: OTAControlResponse) {
        switch response.status {
        case .receiving:
            phase = .transferring(progress: Double(response.progressPct ?? 0) / 100)
        case .verifying:
            phase = .awaitingDeviceVerification
        case .success:
            phase = .success(version: response.version ?? "unknown")
        case .error:
            phase = .failed(response.code ?? "unknown_error")
        }
    }

    private func download(from url: URL) async throws -> URL {
        try await withCheckedThrowingContinuation { continuation in
            self.downloadContinuation = continuation
            let task = session.downloadTask(with: url)
            task.resume()
        }
    }

    private func transfer(_ data: Data, using bleManager: RideDialBLEManager) async throws {
        let chunkSize = max(20, bleManager.maximumWriteLength)
        var offset = 0
        while offset < data.count {
            let end = min(offset + chunkSize, data.count)
            let chunk = data.subdata(in: offset..<end)
            bleManager.writeOTAData(chunk)
            offset = end
            let progress = Double(offset) / Double(data.count)
            await MainActor.run { self.phase = .transferring(progress: progress) }
            // Brief pacing so we don't flood CoreBluetooth's internal
            // write queue faster than the link can actually drain it.
            try await Task.sleep(nanoseconds: 4_000_000)
        }
        bleManager.writeOTAControl(.commit)
    }

    private static func readAndHash(_ url: URL) throws -> (Data, String) {
        let data = try Data(contentsOf: url)
        let digest = SHA256.hash(data: data)
        let hex = digest.map { String(format: "%02x", $0) }.joined()
        return (data, hex)
    }
}

extension OTAManager: URLSessionDownloadDelegate {
    func urlSession(_ session: URLSession, downloadTask: URLSessionDownloadTask, didWriteData bytesWritten: Int64, totalBytesWritten: Int64, totalBytesExpectedToWrite: Int64) {
        guard totalBytesExpectedToWrite > 0 else { return }
        phase = .downloading(progress: Double(totalBytesWritten) / Double(totalBytesExpectedToWrite))
    }

    func urlSession(_ session: URLSession, downloadTask: URLSessionDownloadTask, didFinishDownloadingTo location: URL) {
        // `location` is deleted by the system as soon as this method
        // returns, so copy it to a stable temp path before resuming the
        // continuation that `download(from:)` is awaiting on.
        let destination = FileManager.default.temporaryDirectory.appendingPathComponent(UUID().uuidString + ".bin")
        do {
            try FileManager.default.copyItem(at: location, to: destination)
            downloadContinuation?.resume(returning: destination)
        } catch {
            downloadContinuation?.resume(throwing: error)
        }
        downloadContinuation = nil
    }

    func urlSession(_ session: URLSession, task: URLSessionTask, didCompleteWithError error: Error?) {
        guard let error else { return }
        downloadContinuation?.resume(throwing: error)
        downloadContinuation = nil
    }
}
