package com.ridedial.ui.settings

import androidx.compose.foundation.background
import androidx.compose.foundation.clickable
import androidx.compose.foundation.interaction.MutableInteractionSource
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.items
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.AlertDialog
import androidx.compose.material3.Button
import androidx.compose.material3.LinearProgressIndicator
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.OutlinedTextField
import androidx.compose.material3.Slider
import androidx.compose.material3.Switch
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.border
import androidx.compose.ui.draw.clip
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.toArgb
import androidx.compose.ui.unit.dp
import androidx.hilt.navigation.compose.hiltViewModel
import androidx.lifecycle.compose.collectAsStateWithLifecycle
import com.ridedial.domain.model.NotificationType
import com.ridedial.ota.OtaProgress
import com.ridedial.ui.components.RideDialListRow
import com.ridedial.ui.theme.RideDialColors

@Composable
fun SettingsScreen(
    viewModel: SettingsViewModel = hiltViewModel(),
) {
    val deviceSettings by viewModel.deviceSettings.collectAsStateWithLifecycle()
    val deviceInfo by viewModel.deviceInfo.collectAsStateWithLifecycle()
    val appPreferences by viewModel.appPreferences.collectAsStateWithLifecycle()
    val otaProgress by viewModel.otaProgress.collectAsStateWithLifecycle()

    var showResetConfirm by remember { mutableStateOf(false) }
    var otaUrl by remember(appPreferences.otaManifestUrl) {
        mutableStateOf(appPreferences.otaManifestUrl ?: com.ridedial.BuildConfig.DEFAULT_OTA_MANIFEST_URL)
    }
    var otaVersion by remember { mutableStateOf("") }

    LazyColumn(
        modifier = Modifier
            .fillMaxWidth()
            .padding(horizontal = 24.dp, vertical = 16.dp),
        verticalArrangement = Arrangement.spacedBy(8.dp),
    ) {
        item { SectionHeader("DEVICE") }
        item {
            RideDialListRow(
                title = "Bluetooth",
                trailing = {
                    Switch(
                        checked = deviceSettings?.bluetoothEnabled ?: true,
                        onCheckedChange = { viewModel.setBluetoothEnabled(it) },
                    )
                },
            )
        }
        item {
            RideDialListRow(
                title = "Firmware version",
                trailing = {
                    Text(
                        deviceInfo?.firmware ?: "--",
                        style = MaterialTheme.typography.labelLarge,
                        color = RideDialColors.TextSecondary,
                    )
                },
            )
        }
        item {
            RideDialListRow(
                title = "Reset device to defaults",
                onClick = { showResetConfirm = true },
                trailing = { Text("RESET", style = MaterialTheme.typography.labelMedium, color = RideDialColors.SpeedZoneFast) },
            )
        }

        item { SectionHeader("DISPLAY") }
        item {
            RideDialListRow(
                title = "Theme",
                onClick = {
                    val next = if (deviceSettings?.theme == "dark") "light" else "dark"
                    viewModel.setTheme(next)
                },
                trailing = { Text((deviceSettings?.theme ?: "dark").uppercase(), style = MaterialTheme.typography.labelMedium, color = RideDialColors.TextSecondary) },
            )
        }
        item {
            BrightnessRow(
                brightness = deviceSettings?.brightness ?: 80,
                onChange = { viewModel.setBrightness(it) },
            )
        }
        item {
            RideDialListRow(
                title = "Night mode",
                onClick = {
                    val next = when (deviceSettings?.nightMode) {
                        "auto" -> "on"
                        "on" -> "off"
                        else -> "auto"
                    }
                    viewModel.setNightMode(next)
                },
                trailing = { Text((deviceSettings?.nightMode ?: "auto").uppercase(), style = MaterialTheme.typography.labelMedium, color = RideDialColors.TextSecondary) },
            )
        }
        item {
            AccentColorRow(
                selectedHex = deviceSettings?.accentColor ?: appPreferences.accentColor,
                onSelect = { viewModel.setAccentColor(it) },
            )
        }

        item { SectionHeader("UNITS & CLOCK") }
        item {
            RideDialListRow(
                title = "Units",
                onClick = {
                    val next = if (deviceSettings?.units == "metric") "imperial" else "metric"
                    viewModel.setUnits(next)
                },
                trailing = { Text((deviceSettings?.units ?: "metric").uppercase(), style = MaterialTheme.typography.labelMedium, color = RideDialColors.TextSecondary) },
            )
        }
        item {
            RideDialListRow(
                title = "Clock format",
                onClick = {
                    val next = if (deviceSettings?.clockFormat == "24h") "12h" else "24h"
                    viewModel.setClockFormat(next)
                },
                trailing = { Text((deviceSettings?.clockFormat ?: "24h"), style = MaterialTheme.typography.labelMedium, color = RideDialColors.TextSecondary) },
            )
        }

        item { SectionHeader("POWER") }
        item {
            StepperRow(
                title = "Auto sleep",
                valueSec = deviceSettings?.autoSleepSec ?: 30,
                onChange = { viewModel.setAutoSleepSec(it) },
            )
        }
        item {
            StepperRow(
                title = "Screen timeout",
                valueSec = deviceSettings?.screenTimeoutSec ?: 60,
                onChange = { viewModel.setScreenTimeoutSec(it) },
            )
        }

        item { SectionHeader("NOTIFICATIONS") }
        items(NotificationType.entries) { type ->
            RideDialListRow(
                title = type.wire.replaceFirstChar { it.uppercase() },
                trailing = {
                    Switch(
                        checked = type.wire in appPreferences.enabledNotificationTypes,
                        onCheckedChange = { viewModel.setNotificationTypeEnabled(type.wire, it) },
                    )
                },
            )
        }

        item { SectionHeader("WEATHER & MUSIC") }
        item {
            RideDialListRow(
                title = "Weather source",
                trailing = { Text("Open-Meteo", style = MaterialTheme.typography.labelMedium, color = RideDialColors.TextSecondary) },
            )
        }
        item {
            RideDialListRow(
                title = "Refresh weather now",
                onClick = { viewModel.refreshWeatherNow() },
            )
        }
        item {
            RideDialListRow(
                title = "Music source",
                trailing = { Text("Active media session", style = MaterialTheme.typography.labelMedium, color = RideDialColors.TextSecondary) },
            )
        }

        item { SectionHeader("FIRMWARE UPDATE") }
        item {
            OutlinedTextField(
                value = otaUrl,
                onValueChange = { otaUrl = it; viewModel.setOtaManifestUrl(it) },
                label = { Text("Firmware URL") },
                modifier = Modifier.fillMaxWidth(),
                singleLine = true,
            )
        }
        item {
            OutlinedTextField(
                value = otaVersion,
                onValueChange = { otaVersion = it },
                label = { Text("Version tag") },
                modifier = Modifier.fillMaxWidth(),
                singleLine = true,
            )
        }
        item {
            Row(horizontalArrangement = Arrangement.spacedBy(12.dp)) {
                Button(
                    onClick = { viewModel.startOtaUpdate(otaUrl, otaVersion.ifBlank { "unspecified" }) },
                    enabled = otaUrl.isNotBlank(),
                ) { Text("Update") }
                if (otaProgress is OtaProgress.Success) {
                    Button(onClick = { viewModel.commitOta() }) { Text("Commit") }
                }
                TextButton(onClick = { viewModel.abortOta() }) { Text("Abort") }
            }
        }
        item { OtaProgressRow(otaProgress) }

        item {
            Text(
                "v${deviceInfo?.firmware ?: "--"} · RIDEDIAL",
                style = MaterialTheme.typography.labelSmall,
                color = RideDialColors.TextTertiary,
                modifier = Modifier.padding(top = 24.dp, bottom = 24.dp),
            )
        }
    }

    if (showResetConfirm) {
        AlertDialog(
            onDismissRequest = { showResetConfirm = false },
            title = { Text("Reset device to defaults?") },
            text = { Text("This writes firmware-default values (brightness, units, accent color, etc.) back to the device's Settings characteristic. It does not erase ride history stored on the device.") },
            confirmButton = {
                TextButton(onClick = { viewModel.resetDeviceToDefaults(); showResetConfirm = false }) { Text("Reset") }
            },
            dismissButton = {
                TextButton(onClick = { showResetConfirm = false }) { Text("Cancel") }
            },
        )
    }
}

@Composable
private fun SectionHeader(text: String) {
    Text(
        text = text,
        style = MaterialTheme.typography.labelSmall,
        color = RideDialColors.TextTertiary,
        modifier = Modifier.padding(top = 12.dp, bottom = 4.dp),
    )
}

@Composable
private fun BrightnessRow(brightness: Int, onChange: (Int) -> Unit) {
    Column(
        modifier = Modifier
            .fillMaxWidth()
            .clip(RoundedCornerShape(14.dp))
            .background(RideDialColors.CardSurface)
            .padding(16.dp),
    ) {
        Row(horizontalArrangement = Arrangement.SpaceBetween, modifier = Modifier.fillMaxWidth()) {
            Text("Brightness", style = MaterialTheme.typography.bodyLarge, color = RideDialColors.TextPrimary)
            Text("$brightness%", style = MaterialTheme.typography.labelMedium, color = RideDialColors.TextSecondary)
        }
        Slider(
            value = brightness.toFloat(),
            onValueChange = { onChange(it.toInt()) },
            valueRange = 0f..100f,
            modifier = Modifier.padding(top = 4.dp),
        )
    }
}

@Composable
private fun StepperRow(title: String, valueSec: Int, onChange: (Int) -> Unit) {
    RideDialListRow(
        title = title,
        trailing = {
            Row(verticalAlignment = Alignment.CenterVertically) {
                TextButton(onClick = { onChange((valueSec - 10).coerceAtLeast(0)) }) { Text("−") }
                Text("${valueSec}s", style = MaterialTheme.typography.labelLarge, color = RideDialColors.TextSecondary)
                TextButton(onClick = { onChange(valueSec + 10) }) { Text("+") }
            }
        },
    )
}

@Composable
private fun AccentColorRow(selectedHex: String, onSelect: (String) -> Unit) {
    Column(
        modifier = Modifier
            .fillMaxWidth()
            .clip(RoundedCornerShape(14.dp))
            .background(RideDialColors.CardSurface)
            .padding(16.dp),
    ) {
        Text("Accent color", style = MaterialTheme.typography.bodyLarge, color = RideDialColors.TextPrimary)
        Row(
            modifier = Modifier.padding(top = 12.dp),
            horizontalArrangement = Arrangement.spacedBy(12.dp),
        ) {
            RideDialColors.AccentPresets.forEach { color ->
                val hex = "#%06x".format(color.toArgb() and 0xFFFFFF)
                val isSelected = selectedHex.equals(hex, ignoreCase = true)
                val interactionSource = remember { MutableInteractionSource() }
                Box(
                    modifier = Modifier
                        .size(32.dp)
                        .clip(CircleShape)
                        .background(color)
                        .then(if (isSelected) Modifier.border(2.dp, Color.White, CircleShape) else Modifier)
                        .clickable(
                            interactionSource = interactionSource,
                            indication = null,
                            onClick = { onSelect(hex) },
                        ),
                )
            }
        }
    }
}

@Composable
private fun OtaProgressRow(progress: OtaProgress) {
    val (text, percent) = when (progress) {
        OtaProgress.Idle -> "Idle" to null
        is OtaProgress.Downloading -> "Downloading ${progress.percent}%" to progress.percent
        is OtaProgress.Sending -> "Sending to device ${progress.percent}%" to progress.percent
        OtaProgress.Verifying -> "Verifying…" to null
        is OtaProgress.Success -> "Updated to ${progress.version}" to 100
        is OtaProgress.Error -> "Error: ${progress.message}" to null
    }
    Column(modifier = Modifier.padding(top = 8.dp)) {
        Text(text, style = MaterialTheme.typography.labelMedium, color = RideDialColors.TextSecondary)
        if (percent != null) {
            LinearProgressIndicator(
                progress = { percent / 100f },
                modifier = Modifier
                    .fillMaxWidth()
                    .padding(top = 4.dp),
            )
        }
    }
}
