import SwiftUI
import UIKit
import UniformTypeIdentifiers

/// Entry point for the "Relay to RideDial" Share Extension.
///
/// See Notifications/NotificationRelay.swift for why this exists: iOS has
/// no API for a third-party app to read other apps' notifications, so
/// this extension is the best-effort, user-initiated alternative. The
/// user shares a notification's text (via whatever "Share"/"Copy"
/// affordance the source app exposes on a message/alert) to RideDial;
/// this extension lets them pick a type and title, then queues it in the
/// shared App Group store (`SharedNotificationStore`) for the main app to
/// relay over BLE the next time it's foregrounded (see
/// `NotificationRelay.drainSharedQueue()`, called from
/// `RideDialApp`'s `scenePhase` handler).
final class ShareViewController: UIViewController {
    override func viewDidLoad() {
        super.viewDidLoad()
        view.backgroundColor = .black
        loadSharedText { [weak self] text in
            DispatchQueue.main.async {
                self?.presentComposeUI(initialBody: text ?? "")
            }
        }
    }

    private func presentComposeUI(initialBody: String) {
        let composeView = ShareComposeView(
            initialBody: initialBody,
            onPost: { [weak self] type, title, body in
                SharedNotificationStore.enqueue(type: type, title: title, body: body)
                self?.extensionContext?.completeRequest(returningItems: nil)
            },
            onCancel: { [weak self] in
                self?.extensionContext?.cancelRequest(withError: NSError(domain: "com.ridedial.share", code: 0))
            }
        )
        let hosting = UIHostingController(rootView: composeView)
        addChild(hosting)
        hosting.view.frame = view.bounds
        hosting.view.autoresizingMask = [.flexibleWidth, .flexibleHeight]
        view.addSubview(hosting.view)
        hosting.didMove(toParent: self)
    }

    private func loadSharedText(completion: @escaping (String?) -> Void) {
        guard
            let item = extensionContext?.inputItems.first as? NSExtensionItem,
            let attachment = item.attachments?.first
        else {
            completion(nil)
            return
        }

        if attachment.hasItemConformingToTypeIdentifier(UTType.plainText.identifier) {
            attachment.loadItem(forTypeIdentifier: UTType.plainText.identifier) { data, _ in
                if let string = data as? String {
                    completion(string)
                } else if let attributed = data as? NSAttributedString {
                    completion(attributed.string)
                } else {
                    completion(nil)
                }
            }
        } else if attachment.hasItemConformingToTypeIdentifier(UTType.url.identifier) {
            attachment.loadItem(forTypeIdentifier: UTType.url.identifier) { data, _ in
                completion((data as? URL)?.absoluteString)
            }
        } else {
            completion(nil)
        }
    }
}
