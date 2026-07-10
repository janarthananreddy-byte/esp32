import SwiftData
import SwiftUI

/// Ride History list — date, distance, avg/max speed, duration per row,
/// per the required feature set. Tapping a row pushes `RideDetailView`
/// with the recorded-route map.
struct RideHistoryView: View {
    @Query(sort: \RideRecord.date, order: .reverse) private var rides: [RideRecord]
    @Environment(\.modelContext) private var modelContext
    @EnvironmentObject private var settingsStore: SettingsStore

    var body: some View {
        NavigationStack {
            ZStack {
                Color.rdBackground.ignoresSafeArea()
                if rides.isEmpty {
                    emptyState
                } else {
                    List {
                        ForEach(rides) { ride in
                            NavigationLink(value: ride) {
                                rideRow(ride)
                            }
                            .listRowBackground(Color.rdBackground)
                        }
                        .onDelete(perform: deleteRides)
                    }
                    .listStyle(.plain)
                    .scrollContentBackground(.hidden)
                }
            }
            .navigationTitle("Ride History")
            .navigationDestination(for: RideRecord.self) { ride in
                RideDetailView(ride: ride)
            }
            .toolbarBackground(Color.rdBackground, for: .navigationBar)
            .toolbarBackground(.visible, for: .navigationBar)
        }
    }

    private var emptyState: some View {
        VStack(spacing: 8) {
            Image(systemName: "bicycle")
                .font(.system(size: 40))
                .foregroundStyle(Color.rdTextTertiary)
            Text("No rides recorded yet")
                .font(RideDialFont.archivo(14, weight: .semibold))
                .foregroundStyle(Color.rdTextSecondary)
        }
    }

    private func rideRow(_ ride: RideRecord) -> some View {
        let isImperial = settingsStore.units == .imperial
        return VStack(alignment: .leading, spacing: 6) {
            Text(ride.date, format: .dateTime.month(.abbreviated).day().year().hour().minute())
                .font(RideDialFont.archivo(13, weight: .semibold))
                .foregroundStyle(Color.rdTextPrimary)
            HStack(spacing: 14) {
                statLabel(String(format: "%.1f %@", displayDistance(ride.distanceKm, imperial: isImperial), isImperial ? "mi" : "km"))
                statLabel(String(format: "avg %.1f", displaySpeed(ride.avgSpeedKmh, imperial: isImperial)))
                statLabel(String(format: "max %.1f", displaySpeed(ride.maxSpeedKmh, imperial: isImperial)))
                statLabel(formattedDuration(ride.durationSec))
            }
        }
        .padding(.vertical, 6)
    }

    private func statLabel(_ text: String) -> some View {
        Text(text)
            .font(RideDialFont.archivo(11, weight: .semibold))
            .foregroundStyle(Color.rdTextSecondary)
    }

    private func formattedDuration(_ seconds: Int) -> String {
        let h = seconds / 3600
        let m = (seconds % 3600) / 60
        return h > 0 ? "\(h)h \(m)m" : "\(m)m"
    }

    private func displayDistance(_ km: Double, imperial: Bool) -> Double {
        imperial ? km * 0.621371 : km
    }

    private func displaySpeed(_ kmh: Double, imperial: Bool) -> Double {
        imperial ? kmh * 0.621371 : kmh
    }

    private func deleteRides(at offsets: IndexSet) {
        for index in offsets {
            modelContext.delete(rides[index])
        }
        try? modelContext.save()
    }
}
