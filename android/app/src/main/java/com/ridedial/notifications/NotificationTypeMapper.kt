package com.ridedial.notifications

import android.app.Notification
import android.content.Context
import android.provider.Telephony
import com.ridedial.domain.model.NotificationType

/**
 * Maps an incoming `StatusBarNotification` to the `type` enum from
 * BLE_PROTOCOL.md §3.8 (`call | sms | whatsapp | telegram | signal |
 * messenger | email`), filtered to the package allowlist named in
 * ARCHITECTURE.md.
 */
object NotificationTypeMapper {
    private const val WHATSAPP = "com.whatsapp"
    private const val WHATSAPP_BUSINESS = "com.whatsapp.w4b"
    private const val TELEGRAM = "org.telegram.messenger"
    private const val SIGNAL = "org.thoughtcrime.securesms"
    private const val MESSENGER = "com.facebook.orca"
    private const val GMAIL = "com.google.android.gm"

    /** Common OEM dialer packages, used as a fallback if `Notification.category` isn't set. */
    private val DIALER_PACKAGES = setOf(
        "com.google.android.dialer",
        "com.android.dialer",
        "com.samsung.android.dialer",
        "com.android.incallui",
    )

    fun classify(context: Context, packageName: String, notification: Notification): NotificationType? {
        if (notification.category == Notification.CATEGORY_CALL || packageName in DIALER_PACKAGES) {
            return NotificationType.CALL
        }
        return when (packageName) {
            WHATSAPP, WHATSAPP_BUSINESS -> NotificationType.WHATSAPP
            TELEGRAM -> NotificationType.TELEGRAM
            SIGNAL -> NotificationType.SIGNAL
            MESSENGER -> NotificationType.MESSENGER
            GMAIL -> NotificationType.EMAIL
            else -> if (isDefaultSmsPackage(context, packageName)) NotificationType.SMS else null
        }
    }

    private fun isDefaultSmsPackage(context: Context, packageName: String): Boolean = try {
        packageName == Telephony.Sms.getDefaultSmsPackage(context)
    } catch (e: Exception) {
        false
    }
}
