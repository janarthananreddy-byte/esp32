import Combine
import Foundation
import MediaPlayer

/// Bridges the phone's media session to the Music Control characteristic
/// (BLE_PROTOCOL.md §3.4).
///
/// Platform limitation (documented honestly, not papered over): iOS does
/// not let a regular third-party app read "now playing" metadata from
/// arbitrary other apps (Spotify, YouTube Music, etc.) the way Android's
/// `MediaSessionManager`/`NotificationListenerService` can enumerate every
/// active session system-wide. `MPMusicPlayerController.systemMusicPlayer`
/// and `MPNowPlayingInfoCenter` reliably cover the *built-in Music app*
/// only. So: Apple Music / local library playback works end-to-end here;
/// Spotify/YTM playback is not observable through this API — there is no
/// public API to enumerate or read another app's now-playing state.
/// `source` is therefore always reported as `.phone` for whatever this
/// bridge can see, never inferred as `.spotify`/`.youtubeMusic`.
final class MusicBridge: ObservableObject {
    @Published private(set) var nowPlaying: MusicNowPlaying?

    /// The most recent volume level the head unit asked for via a
    /// `{"type":"command","action":"volume"}` frame. iOS gives third-party
    /// apps no public, headless API to actually set the system output
    /// volume — `MPMusicPlayerController.volume`'s setter has been a
    /// documented no-op since iOS 7, and the only sanctioned mechanism
    /// (`MPVolumeView`) requires a user physically dragging an on-screen
    /// slider. We surface the requested value here for the UI to display
    /// ("device asked for 60%") rather than pretending to apply it
    /// silently.
    @Published private(set) var lastRequestedVolume: Int?

    private let musicPlayer = MPMusicPlayerController.systemMusicPlayer
    private let commandCenter = MPRemoteCommandCenter.shared()
    private weak var bleManager: RideDialBLEManager?
    private var cancellables = Set<AnyCancellable>()

    init(bleManager: RideDialBLEManager) {
        self.bleManager = bleManager
        observeNowPlaying()
        observeIncomingCommands()
        configureRemoteCommandCenter()
    }

    func start() {
        musicPlayer.beginGeneratingPlaybackNotifications()
        publishCurrentState()
    }

    func stop() {
        musicPlayer.endGeneratingPlaybackNotifications()
    }

    // MARK: Phone -> Device

    private func observeNowPlaying() {
        NotificationCenter.default.publisher(for: .MPMusicPlayerControllerNowPlayingItemDidChange, object: musicPlayer)
            .merge(with: NotificationCenter.default.publisher(for: .MPMusicPlayerControllerPlaybackStateDidChange, object: musicPlayer))
            .sink { [weak self] _ in self?.publishCurrentState() }
            .store(in: &cancellables)
    }

    private func publishCurrentState() {
        let item = musicPlayer.nowPlayingItem
        let state = MusicNowPlaying(
            track: item?.title,
            artist: item?.artist,
            album: item?.albumTitle,
            isPlaying: musicPlayer.playbackState == .playing,
            volume: nil,
            source: .phone
        )
        nowPlaying = state
        bleManager?.writeNowPlaying(state)
    }

    // MARK: Device -> Phone (button presses on the head unit)

    private func observeIncomingCommands() {
        bleManager?.musicMessages
            .sink { [weak self] message in
                guard case let .command(command) = message else { return }
                self?.handle(command)
            }
            .store(in: &cancellables)
    }

    private func handle(_ command: MusicCommand) {
        switch command.action {
        case .play:
            musicPlayer.play()
        case .pause:
            musicPlayer.pause()
        case .next:
            musicPlayer.skipToNextItem()
        case .previous:
            musicPlayer.skipToPreviousItem()
        case .volume:
            lastRequestedVolume = command.value
        }
    }

    /// Also wires the OS-level lock-screen/Control-Center transport
    /// controls to the same player, so a play/pause from either the phone
    /// UI or the head unit stays in sync.
    private func configureRemoteCommandCenter() {
        commandCenter.playCommand.addTarget { [weak self] _ in
            self?.musicPlayer.play()
            return .success
        }
        commandCenter.pauseCommand.addTarget { [weak self] _ in
            self?.musicPlayer.pause()
            return .success
        }
        commandCenter.nextTrackCommand.addTarget { [weak self] _ in
            self?.musicPlayer.skipToNextItem()
            return .success
        }
        commandCenter.previousTrackCommand.addTarget { [weak self] _ in
            self?.musicPlayer.skipToPreviousItem()
            return .success
        }
    }
}
