import Foundation

/// BLE_PROTOCOL.md §3.7 — Weather characteristic. Write only, Phone→Device.
struct WeatherPayload: Codable, Equatable {
    /// `condition`/`icon` ∈ sunny | cloudy | rainy — maps directly to the
    /// three ring-screen weather glyphs (docs/DESIGN_SPEC.md).
    enum Condition: String, Codable {
        case sunny, cloudy, rainy
    }

    var temperature: Int
    var condition: Condition
    var icon: Condition
    var humidity: Int
    var windKph: Double
}
