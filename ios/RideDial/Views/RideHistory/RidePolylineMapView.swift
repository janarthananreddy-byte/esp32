import MapKit
import SwiftUI

/// UIKit-bridged map with a polyline overlay for a ride's recorded route.
/// Uses the classic `MKMapView` bridged via `UIViewRepresentable` rather
/// than SwiftUI's newer declarative `Map(position:) { MapPolyline(...) }`
/// API — both work on this project's iOS 17+ deployment target, but the
/// `MKMapView` bridge is the simpler, more broadly-documented way to get
/// an overlay renderer with full control (stroke color/width) and was
/// written before the deployment target was raised for SwiftData (see
/// ios/README.md's "Deviations from the brief" section); it's still a
/// perfectly reasonable, fully-supported choice, just not the newest API.
struct RidePolylineMapView: UIViewRepresentable {
    let coordinates: [CLLocationCoordinate2D]

    func makeUIView(context: Context) -> MKMapView {
        let mapView = MKMapView()
        mapView.pointOfInterestFilter = .excludingAll
        mapView.isRotateEnabled = false
        mapView.isPitchEnabled = false
        mapView.delegate = context.coordinator
        return mapView
    }

    func updateUIView(_ mapView: MKMapView, context: Context) {
        mapView.removeOverlays(mapView.overlays)
        guard coordinates.count > 1 else { return }
        let polyline = MKPolyline(coordinates: coordinates, count: coordinates.count)
        mapView.addOverlay(polyline)
        mapView.setVisibleMapRect(
            polyline.boundingMapRect,
            edgePadding: UIEdgeInsets(top: 32, left: 32, bottom: 32, right: 32),
            animated: false
        )
    }

    func makeCoordinator() -> Coordinator { Coordinator() }

    final class Coordinator: NSObject, MKMapViewDelegate {
        func mapView(_ mapView: MKMapView, rendererFor overlay: MKOverlay) -> MKOverlayRenderer {
            guard let polyline = overlay as? MKPolyline else { return MKOverlayRenderer(overlay: overlay) }
            let renderer = MKPolylineRenderer(polyline: polyline)
            renderer.strokeColor = UIColor(Color.rdAccentDefault)
            renderer.lineWidth = 4
            return renderer
        }
    }
}
