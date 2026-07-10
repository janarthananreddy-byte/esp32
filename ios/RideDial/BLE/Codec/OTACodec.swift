import Foundation

/// Codec for the OTA Control characteristic's JSON frames
/// (BLE_PROTOCOL.md §3.9). The OTA Data characteristic itself carries raw
/// binary chunks with no JSON envelope — see OTA/OTAManager.swift, which
/// writes those chunks directly via `RideDialBLEManager.writeOTAData(_:)`.
enum OTACodec {
    private struct BeginFrame: Encodable {
        var action = "begin"
        var sizeBytes: Int
        var sha256: String
        var version: String
    }

    private struct ActionOnlyFrame: Encodable {
        var action: String
    }

    static func encode(_ request: OTAControlRequest) throws -> Data {
        switch request {
        case let .begin(sizeBytes, sha256, version):
            return try RideDialJSON.encoder.encode(BeginFrame(sizeBytes: sizeBytes, sha256: sha256, version: version))
        case .abort:
            return try RideDialJSON.encoder.encode(ActionOnlyFrame(action: "abort"))
        case .commit:
            return try RideDialJSON.encoder.encode(ActionOnlyFrame(action: "commit"))
        }
    }

    static func decodeResponse(_ data: Data) throws -> OTAControlResponse {
        try RideDialJSON.decoder.decode(OTAControlResponse.self, from: data)
    }
}
