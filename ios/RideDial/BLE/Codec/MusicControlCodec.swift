import Foundation

/// Codec for the Music Control characteristic (BLE_PROTOCOL.md §3.4,
/// Read/Write/Notify, bidirectional). Two JSON shapes share the
/// characteristic; incoming frames are disambiguated by peeking at "type"
/// before picking a concrete `Decodable` type.
enum MusicControlCodec {
    static func decode(_ data: Data) throws -> MusicControlMessage {
        guard !data.isEmpty else { throw BLECodecError.emptyPayload }
        let probe = try RideDialJSON.decoder.decode(TypeProbe.self, from: data)
        switch probe.type {
        case "nowPlaying":
            return .nowPlaying(try RideDialJSON.decoder.decode(MusicNowPlaying.self, from: data))
        case "command":
            return .command(try RideDialJSON.decoder.decode(MusicCommand.self, from: data))
        default:
            throw BLECodecError.unknownMessageType(probe.type)
        }
    }

    static func encode(_ nowPlaying: MusicNowPlaying) throws -> Data {
        try RideDialJSON.encoder.encode(nowPlaying)
    }

    private struct TypeProbe: Decodable {
        var type: String
    }
}
