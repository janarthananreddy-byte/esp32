import UIKit

/// Explicit `UIApplicationDelegate` (wired via `@UIApplicationDelegateAdaptor`
/// in RideDialApp.swift) whose sole job is to force `RideDialBLEManager.shared`
/// — and therefore its `CBCentralManager` — into existence as early as
/// possible in the app lifecycle.
///
/// This matters for CoreBluetooth background restoration: when iOS
/// relaunches the app in the background after the system silently
/// reconnects to a bonded RideDial peripheral, it needs a
/// `CBCentralManager` with a matching restore identifier already
/// listening so `centralManager(_:willRestoreState:)` can be delivered. A
/// central manager created lazily from a SwiftUI `View.onAppear` could
/// easily miss this on a background launch, since views aren't guaranteed
/// to appear then. Touching `RideDialBLEManager.shared` in this delegate's
/// stored-property initializer (which runs before
/// `application(_:didFinishLaunchingWithOptions:)`) is early enough.
final class RideDialAppDelegate: NSObject, UIApplicationDelegate {
    let bleManager = RideDialBLEManager.shared

    func application(_ application: UIApplication, didFinishLaunchingWithOptions launchOptions: [UIApplication.LaunchOptionsKey: Any]? = nil) -> Bool {
        true
    }
}
