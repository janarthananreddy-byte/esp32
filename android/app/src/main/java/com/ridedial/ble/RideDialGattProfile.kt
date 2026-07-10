package com.ridedial.ble

import java.util.UUID

/**
 * GATT service/characteristic UUIDs, verbatim from docs/BLE_PROTOCOL.md §2.
 * These MUST match the firmware's `bluetooth/GattServer.cpp` exactly — do
 * not edit without updating the protocol doc first (see
 * docs/FUTURE_EXTENSIONS.md, "Adding a new BLE characteristic").
 */
object RideDialGattProfile {

    /** Base pattern `8e4000XX-f315-4f60-9fb8-524944454449`, suffix spells "RIDEDI". */
    private fun uuid(shortId: String): UUID = UUID.fromString("8e4000$shortId-f315-4f60-9fb8-524944454449")

    val SERVICE: UUID = uuid("00")

    val CHAR_DEVICE_INFO: UUID = uuid("01")
    val CHAR_BATTERY: UUID = uuid("02")
    val CHAR_RIDE_DATA: UUID = uuid("03")
    val CHAR_MUSIC_CONTROL: UUID = uuid("04")
    val CHAR_NAVIGATION: UUID = uuid("05")
    val CHAR_SETTINGS: UUID = uuid("06")
    val CHAR_WEATHER: UUID = uuid("07")
    val CHAR_NOTIFICATIONS: UUID = uuid("08")
    val CHAR_OTA_CONTROL: UUID = uuid("09")
    val CHAR_OTA_DATA: UUID = uuid("0a")

    /** Standard Client Characteristic Configuration Descriptor (enables notify/indicate). */
    val CLIENT_CHARACTERISTIC_CONFIG: UUID = UUID.fromString("00002902-0000-1000-8000-00805f9b34fb")

    /** Characteristics the app subscribes to (Notify) on connect, per §2. */
    val NOTIFY_CHARACTERISTICS: List<UUID> = listOf(
        CHAR_BATTERY,
        CHAR_RIDE_DATA,
        CHAR_MUSIC_CONTROL,
        CHAR_SETTINGS,
        CHAR_OTA_CONTROL,
    )

    /** Negotiated MTU firmware requests via `esp_ble_gatt_set_local_mtu(247)`. */
    const val REQUESTED_MTU = 247

    /** Advertised device name prefix: `RideDial-XXXX`. */
    const val DEVICE_NAME_PREFIX = "RideDial-"
}
