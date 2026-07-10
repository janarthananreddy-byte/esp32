import CoreLocation
import SwiftUI

/// Per-ride detail screen: recorded-route map + a stat grid (distance,
/// avg/max speed, duration, calories).
struct RideDetailView: View {
    let ride: RideRecord
    @EnvironmentObject private var settingsStore: SettingsStore

    private var isImperial: Bool { settingsStore.units == .imperial }

    private var coordinates: [CLLocationCoordinate2D] {
        ride.points
            .sorted(by: { $0.sequence < $1.sequence })
            .map { CLLocationCoordinate2D(latitude: $0.latitude, longitude: $0.longitude) }
    }

    var body: some View {
        ScrollView {
            VStack(spacing: 20) {
                if coordinates.count > 1 {
                    RidePolylineMapView(coordinates: coordinates)
                        .frame(height: 260)
                        .clipShape(RoundedRectangle(cornerRadius: 14))
                        .padding(.horizontal, 20)
                } else {
                    noRouteState
                }
                statsGrid
            }
            .padding(.vertical, 20)
        }
        .background(Color.rdBackground.ignoresSafeArea())
        .navigationTitle(ride.date.formatted(date: .abbreviated, time: .shortened))
        .navigationBarTitleDisplayMode(.inline)
        .toolbarBackground(Color.rdBackground, for: .navigationBar)
        .toolbarBackground(.visible, for: .navigationBar)
    }

    private var noRouteState: some View {
        VStack(spacing: 8) {
            Image(systemName: "map")
                .font(.system(size: 32))
                .foregroundStyle(Color.rdTextTertiary)
            Text("No route recorded for this ride")
                .font(RideDialFont.archivo(13))
                .foregroundStyle(Color.rdTextSecondary)
        }
        .frame(height: 140)
    }

    private var statsGrid: some View {
        LazyVGrid(columns: [GridItem(.flexible()), GridItem(.flexible())], spacing: 14) {
            statCard(title: "DISTANCE", value: String(format: "%.2f %@", displayDistance(ride.distanceKm), isImperial ? "mi" : "km"))
            statCard(title: "AVG SPEED", value: String(format: "%.1f %@", displaySpeed(ride.avgSpeedKmh), isImperial ? "mph" : "km/h"))
            statCard(title: "MAX SPEED", value: String(format: "%.1f %@", displaySpeed(ride.maxSpeedKmh), isImperial ? "mph" : "km/h"))
            statCard(title: "DURATION", value: formattedDuration(ride.durationSec))
            statCard(title: "CALORIES", value: "\(ride.calories) kcal")
        }
        .padding(.horizontal, 20)
    }

    private func statCard(title: String, value: String) -> some View {
        VStack(alignment: .leading, spacing: 6) {
            Text(title)
                .font(RideDialFont.archivo(10, weight: .semibold))
                .foregroundStyle(Color.rdTextSecondary)
                .tracking(1.5)
            Text(value)
                .font(RideDialFont.barlowCondensed(26, weight: .bold))
                .foregroundStyle(Color.rdTextPrimary)
        }
        .frame(maxWidth: .infinity, alignment: .leading)
        .padding(14)
        .background(Color.rdCardSurface)
        .clipShape(RoundedRectangle(cornerRadius: 14))
    }

    private func formattedDuration(_ seconds: Int) -> String {
        let h = seconds / 3600
        let m = (seconds % 3600) / 60
        let s = seconds % 60
        return h > 0 ? String(format: "%dh %02dm", h, m) : String(format: "%dm %02ds", m, s)
    }

    private func displayDistance(_ km: Double) -> Double { isImperial ? km * 0.621371 : km }
    private func displaySpeed(_ kmh: Double) -> Double { isImperial ? kmh * 0.621371 : kmh }
}
