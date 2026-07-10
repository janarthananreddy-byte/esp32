import Foundation

/// BLE_PROTOCOL.md §3.5 — Navigation characteristic. Write only,
/// Phone→Device. See Navigation/NavigationRelay.swift for the honest
/// platform-capability writeup on where turn data can realistically come
/// from on iOS.
struct NavState: Codable, Equatable {
    enum Turn: String, Codable {
        case left, right
        case slightLeft = "slight_left"
        case slightRight = "slight_right"
        case uturn
        case straight
        case arrive
    }

    var active: Bool
    var nextTurn: Turn?
    var distanceM: Int?
    var street: String?
    var eta: String?
    var etaMinutes: Int?

    /// Convenience for clearing the nav overlay on the device: `{"active": false}`.
    static let cleared = NavState(active: false, nextTurn: nil, distanceM: nil, street: nil, eta: nil, etaMinutes: nil)
}
