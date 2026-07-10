import Foundation

/// Shared JSON encoder/decoder configuration for all RideDial BLE codecs.
/// BLE_PROTOCOL.md §2 mandates compact UTF-8 JSON (no pretty-printing) to
/// minimize bytes on the wire; the default `JSONEncoder` already omits
/// whitespace, so no extra `outputFormatting` is needed beyond disabling
/// escaped forward slashes (firmware's ArduinoJson emits them unescaped).
enum RideDialJSON {
    static let encoder: JSONEncoder = {
        let encoder = JSONEncoder()
        encoder.outputFormatting = [.withoutEscapingSlashes]
        return encoder
    }()

    static let decoder = JSONDecoder()
}

enum BLECodecError: Error, Equatable {
    case emptyPayload
    case unknownMessageType(String)
}
