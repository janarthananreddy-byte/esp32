import Foundation

/// BLE_PROTOCOL.md §3.4 — Music Control characteristic. Read/Write/Notify,
/// bidirectional. Two distinct JSON shapes share the same characteristic,
/// disambiguated by the "type" field.
enum MusicSource: String, Codable {
    case spotify
    case appleMusic = "apple_music"
    case youtubeMusic = "youtube_music"
    case phone
}

/// "Now playing" state. Sent Device→Phone (notify, on track change, and as
/// the Read response) and Phone→Device (write, whenever the phone-side
/// player state changes) so firmware can render the dashboard music row.
struct MusicNowPlaying: Codable, Equatable {
    var type: String = "nowPlaying"
    var track: String?
    var artist: String?
    var album: String?
    var isPlaying: Bool?
    var volume: Int?
    var source: MusicSource?
}

/// Device→Phone only — a physical control-button press on the head unit,
/// delivered as a notify with type:"command". The phone acts on it against
/// the OS media session (see Music/MusicBridge.swift).
struct MusicCommand: Codable, Equatable {
    enum Action: String, Codable {
        case play, pause, next, previous, volume
    }

    var type: String = "command"
    var action: Action
    var value: Int?
}

/// The Music Control characteristic can carry either shape; peek at "type"
/// to decide which one a given notification/read is (see
/// BLE/Codec/MusicControlCodec.swift).
enum MusicControlMessage: Equatable {
    case nowPlaying(MusicNowPlaying)
    case command(MusicCommand)
}
