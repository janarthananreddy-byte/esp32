package com.ridedial.ui.pairing

import android.Manifest
import android.os.Build
import androidx.activity.compose.rememberLauncherForActivityResult
import androidx.activity.result.contract.ActivityResultContracts
import androidx.compose.animation.AnimatedVisibility
import androidx.compose.foundation.background
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.PaddingValues
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.items
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.filled.Bluetooth
import androidx.compose.material3.Button
import androidx.compose.material3.CircularProgressIndicator
import androidx.compose.material3.Icon
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.text.style.TextAlign
import androidx.compose.ui.unit.dp
import androidx.hilt.navigation.compose.hiltViewModel
import androidx.lifecycle.compose.collectAsStateWithLifecycle
import com.ridedial.ble.ConnectionState
import com.ridedial.ble.RideDialScanResult
import com.ridedial.ui.components.RideDialListRow
import com.ridedial.ui.components.RssiBars
import com.ridedial.ui.components.StatusDot
import com.ridedial.ui.theme.RideDialColors

private val runtimePermissions: Array<String> = buildList {
    if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.S) {
        add(Manifest.permission.BLUETOOTH_SCAN)
        add(Manifest.permission.BLUETOOTH_CONNECT)
    } else {
        add(Manifest.permission.ACCESS_FINE_LOCATION)
    }
    if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.TIRAMISU) {
        add(Manifest.permission.POST_NOTIFICATIONS)
    }
}.toTypedArray()

@Composable
fun PairingScreen(
    viewModel: PairingViewModel = hiltViewModel(),
) {
    val connectionState by viewModel.connectionState.collectAsStateWithLifecycle()
    val scanResults by viewModel.scanResults.collectAsStateWithLifecycle()
    var hasPermissions by remember { mutableStateOf(false) }

    val permissionLauncher = rememberLauncherForActivityResult(
        contract = ActivityResultContracts.RequestMultiplePermissions(),
    ) { results ->
        hasPermissions = results.values.all { it }
        if (hasPermissions) viewModel.startScan()
    }

    LaunchedEffect(Unit) {
        permissionLauncher.launch(runtimePermissions)
    }

    val isScanningOrConnecting = connectionState is ConnectionState.Scanning ||
        connectionState is ConnectionState.Connecting ||
        connectionState is ConnectionState.Bonding ||
        connectionState is ConnectionState.DiscoveringServices

    Column(
        modifier = Modifier
            .fillMaxSize()
            .padding(24.dp),
        horizontalAlignment = Alignment.CenterHorizontally,
    ) {
        Text(
            "BLUETOOTH",
            style = MaterialTheme.typography.labelSmall,
            color = RideDialColors.TextSecondary,
            modifier = Modifier.padding(top = 12.dp),
        )

        Box(
            modifier = Modifier
                .padding(top = 24.dp)
                .size(54.dp)
                .clip(CircleShape)
                .background(RideDialColors.BtIconBgPairing),
            contentAlignment = Alignment.Center,
        ) {
            Icon(
                imageVector = Icons.Filled.Bluetooth,
                contentDescription = null,
                tint = RideDialColors.BluetoothBlue,
                modifier = Modifier.size(26.dp),
            )
        }

        Text(
            text = statusLine(connectionState),
            style = MaterialTheme.typography.labelMedium,
            color = RideDialColors.TextSecondary,
            textAlign = TextAlign.Center,
            modifier = Modifier.padding(top = 16.dp),
        )

        AnimatedVisibility(visible = isScanningOrConnecting) {
            CircularProgressIndicator(
                modifier = Modifier
                    .padding(top = 12.dp)
                    .size(20.dp),
                strokeWidth = 2.dp,
                color = RideDialColors.ConnectingYellow,
            )
        }

        if (!hasPermissions) {
            Button(
                onClick = { permissionLauncher.launch(runtimePermissions) },
                modifier = Modifier.padding(top = 24.dp),
            ) {
                Text("Grant Bluetooth permissions")
            }
        }

        LazyColumn(
            modifier = Modifier
                .fillMaxWidth()
                .padding(top = 24.dp),
            verticalArrangement = Arrangement.spacedBy(8.dp),
            contentPadding = PaddingValues(bottom = 24.dp),
        ) {
            items(scanResults, key = { it.address }) { result ->
                ScanResultRow(
                    result = result,
                    isConnectedAddress = (connectionState as? ConnectionState.Connected)?.address == result.address,
                    isConnectingAddress = (connectionState as? ConnectionState.Connecting)?.address == result.address ||
                        (connectionState as? ConnectionState.Bonding)?.address == result.address ||
                        (connectionState as? ConnectionState.DiscoveringServices)?.address == result.address,
                    onClick = { viewModel.connect(result.address) },
                    onLongClick = { viewModel.forget(result.address) },
                )
            }
        }

        Text(
            "TAP TO PAIR · HOLD TO FORGET",
            style = MaterialTheme.typography.labelSmall,
            color = RideDialColors.TextTertiary,
            modifier = Modifier.padding(top = 8.dp),
        )
    }
}

@Composable
private fun ScanResultRow(
    result: RideDialScanResult,
    isConnectedAddress: Boolean,
    isConnectingAddress: Boolean,
    onClick: () -> Unit,
    onLongClick: () -> Unit,
) {
    val dotColor = when {
        isConnectedAddress -> RideDialColors.ConnectedGreen
        isConnectingAddress -> RideDialColors.ConnectingYellow
        else -> RideDialColors.IdleDot
    }
    val stateText = when {
        isConnectedAddress -> "CONNECTED"
        isConnectingAddress -> "CONNECTING…"
        else -> "PAIR"
    }
    val stateColor = when {
        isConnectedAddress -> RideDialColors.ConnectedGreen
        isConnectingAddress -> RideDialColors.ConnectingYellow
        else -> RideDialColors.TextTertiary
    }
    RideDialListRow(
        title = result.name ?: result.address,
        onClick = onClick,
        onLongClick = onLongClick,
        leading = { StatusDot(color = dotColor, pulsing = isConnectingAddress) },
        trailing = {
            Column(horizontalAlignment = Alignment.End) {
                Text(stateText, style = MaterialTheme.typography.labelMedium, color = stateColor)
                RssiBars(rssi = result.rssi, modifier = Modifier.padding(top = 4.dp))
            }
        },
    )
}

private fun statusLine(state: ConnectionState): String = when (state) {
    is ConnectionState.Scanning -> "Scanning for devices"
    is ConnectionState.Connecting -> "Connecting to ${state.name ?: state.address}…"
    is ConnectionState.Bonding -> "Pairing…"
    is ConnectionState.DiscoveringServices -> "Connecting to ${state.name ?: state.address}…"
    is ConnectionState.Connected -> "Connected to ${state.name ?: state.address}"
    is ConnectionState.Disconnected -> if (state.willAutoReconnect) "Reconnecting…" else "Disconnected"
    is ConnectionState.Failed -> "Connection error: ${state.reason}"
    ConnectionState.Idle -> "Idle"
}
