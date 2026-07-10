import CoreLocation
import Foundation

/// Minimal client for the free, no-API-key Open-Meteo forecast endpoint
/// (https://api.open-meteo.com/v1/forecast). Plain `URLSession` +
/// `Codable`, no third-party SDK, per the project's zero-dependency
/// constraint.
struct OpenMeteoClient {
    struct Result {
        var temperatureC: Double
        var humidityPercent: Int
        var windKph: Double
        var condition: WeatherPayload.Condition
    }

    enum ClientError: Error {
        case badResponse
    }

    private let session: URLSession

    init(session: URLSession = .shared) {
        self.session = session
    }

    func fetch(latitude: CLLocationDegrees, longitude: CLLocationDegrees) async throws -> Result {
        var components = URLComponents(string: "https://api.open-meteo.com/v1/forecast")!
        components.queryItems = [
            URLQueryItem(name: "latitude", value: String(latitude)),
            URLQueryItem(name: "longitude", value: String(longitude)),
            URLQueryItem(name: "current", value: "temperature_2m,relative_humidity_2m,wind_speed_10m,weather_code"),
            URLQueryItem(name: "wind_speed_unit", value: "kmh"),
        ]
        guard let url = components.url else { throw ClientError.badResponse }
        let (data, response) = try await session.data(from: url)
        guard let http = response as? HTTPURLResponse, 200..<300 ~= http.statusCode else {
            throw ClientError.badResponse
        }
        let decoded = try JSONDecoder().decode(ForecastResponse.self, from: data)
        return Result(
            temperatureC: decoded.current.temperature2m,
            humidityPercent: Int(decoded.current.relativeHumidity2m.rounded()),
            windKph: decoded.current.windSpeed10m,
            condition: Self.condition(forWeatherCode: decoded.current.weatherCode)
        )
    }

    /// Maps Open-Meteo's WMO weather codes to RideDial's three-glyph
    /// condition set (BLE_PROTOCOL.md §3.7: sunny | cloudy | rainy).
    /// Reference: https://open-meteo.com/en/docs (WMO Weather interpretation codes).
    static func condition(forWeatherCode code: Int) -> WeatherPayload.Condition {
        switch code {
        case 0, 1:
            return .sunny
        case 2, 3, 45, 48:
            return .cloudy
        case 51, 53, 55, 56, 57, // drizzle
             61, 63, 65, 66, 67, // rain
             71, 73, 75, 77, // snow
             80, 81, 82, // rain showers
             85, 86, // snow showers
             95, 96, 99: // thunderstorm
            return .rainy
        default:
            return .cloudy
        }
    }

    private struct ForecastResponse: Decodable {
        struct Current: Decodable {
            var temperature2m: Double
            var relativeHumidity2m: Double
            var windSpeed10m: Double
            var weatherCode: Int

            enum CodingKeys: String, CodingKey {
                case temperature2m = "temperature_2m"
                case relativeHumidity2m = "relative_humidity_2m"
                case windSpeed10m = "wind_speed_10m"
                case weatherCode = "weather_code"
            }
        }
        var current: Current
    }
}
