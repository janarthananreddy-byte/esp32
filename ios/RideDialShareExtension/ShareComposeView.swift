import SwiftUI

/// The share sheet's compose UI: pick a notification type, edit the
/// title/message, then hand off to `SharedNotificationStore` via the
/// `onPost` callback. Intentionally simple — this is a manual, best-effort
/// relay path (see ShareViewController's doc comment), not a full
/// notification composer.
struct ShareComposeView: View {
    let initialBody: String
    let onPost: (NotificationPayload.Kind, String, String) -> Void
    let onCancel: () -> Void

    @State private var selectedType: NotificationPayload.Kind = .sms
    @State private var title: String = ""
    @State private var messageBody: String

    init(
        initialBody: String,
        onPost: @escaping (NotificationPayload.Kind, String, String) -> Void,
        onCancel: @escaping () -> Void
    ) {
        self.initialBody = initialBody
        self.onPost = onPost
        self.onCancel = onCancel
        _messageBody = State(initialValue: initialBody)
    }

    var body: some View {
        NavigationStack {
            Form {
                Section("Relay to RideDial") {
                    Picker("Type", selection: $selectedType) {
                        ForEach(NotificationPayload.Kind.allCases) { kind in
                            Text(kind.displayName).tag(kind)
                        }
                    }
                    TextField("Title (e.g. sender name)", text: $title)
                    TextField("Message", text: $messageBody, axis: .vertical)
                        .lineLimit(3...6)
                } footer: {
                    Text("This is sent to your RideDial bike computer the next time the app is open and connected.")
                }
            }
            .navigationTitle("Relay to RideDial")
            .navigationBarTitleDisplayMode(.inline)
            .toolbar {
                ToolbarItem(placement: .cancellationAction) {
                    Button("Cancel", action: onCancel)
                }
                ToolbarItem(placement: .confirmationAction) {
                    Button("Send") { onPost(selectedType, title, messageBody) }
                        .disabled(title.isEmpty && messageBody.isEmpty)
                }
            }
        }
    }
}
