package com.ridedial.ota

/** UI-observable state for an in-flight OTA update, driven by [OtaManager]. */
sealed interface OtaProgress {
    data object Idle : OtaProgress
    data class Downloading(val percent: Int) : OtaProgress
    data class Sending(val percent: Int) : OtaProgress
    data object Verifying : OtaProgress
    data class Success(val version: String) : OtaProgress
    data class Error(val message: String) : OtaProgress
}
