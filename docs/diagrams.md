# Diagrams

## Data Flow

```mermaid
flowchart LR
    subgraph ESP32["RideDial Device"]
        SENS[Speed/GPS Sensors] --> RM[RideManager]
        BAT[Battery ADC] --> PM[Power/Battery Mgr]
        RM --> SNAP[RideSnapshot]
        SNAP --> UID[Dashboard UI]
        SNAP --> BLES[BLE Ride Data Char]
        PM --> BLEB[BLE Battery Char]
        WMOD[Weather Mgr] --> UID
        MMOD[Music Mgr] --> UID
        NMOD[Navigation Mgr] --> UID
        SETM[Settings Mgr] <--> NVS[(NVS/LittleFS)]
    end
    subgraph Phone["Mobile App"]
        WAPI[Weather API] --> WBLE[Write Weather Char]
        MEDIA[Media Session] <--> MBLE[Music Control Char]
        NAV[Maps/Nav] --> NBLE[Write Navigation Char]
        NOTIF[Notification Listener] --> NOTBLE[Write Notifications Char]
        RHIST[(Ride History DB)]
    end
    BLES -- notify 1Hz --> RHIST
    WBLE --> WMOD
    MBLE <--> MMOD
    NBLE --> NMOD
    NOTBLE --> UID
    BLEB -- notify --> Phone
```

## Device State Machine

```mermaid
stateDiagram-v2
    [*] --> Boot
    Boot --> StartScreen: init complete
    StartScreen --> Dashboard: press START
    Dashboard --> Paused: auto-pause (no motion) / manual pause
    Paused --> Dashboard: resume
    Dashboard --> Summary: press STOP / long-press
    Summary --> StartScreen: ack
    StartScreen --> Sleep: auto-sleep timeout
    Dashboard --> Sleep: auto-sleep timeout (screen only, ride continues)
    Sleep --> Dashboard: wake (button/motion), ride resumes on screen
    Sleep --> StartScreen: wake, no active ride
    StartScreen --> SettingsMenu: swipe/button
    SettingsMenu --> BluetoothPairing: select Bluetooth row
    BluetoothPairing --> SettingsMenu: back
    SettingsMenu --> StartScreen: back
```

## BLE Connection Sequence

```mermaid
sequenceDiagram
    participant App as Mobile App
    participant Dev as RideDial (NimBLE)
    App->>Dev: BLE Scan (filter by Service UUID 8e400000-...)
    Dev-->>App: Advertisement (RideDial-XXXX)
    App->>Dev: Connect
    Dev-->>App: Connected, MTU negotiate (247)
    App->>Dev: Pair (LE Secure Connections)
    Dev-->>App: Bonded, keys stored (NVS)
    App->>Dev: Read Device Info
    App->>Dev: Read Battery
    App->>Dev: Subscribe Ride Data / Battery / Music / Settings notify
    App->>Dev: Write Weather
    Dev-->>App: Ride Data notify @1Hz (while riding)
    Note over App,Dev: On disconnect, Dev resumes advertising;<br/>App reconnects via bonded autoConnect, no re-pair needed
```

## OTA Sequence

```mermaid
sequenceDiagram
    participant App
    participant Dev as Firmware (ota/ module)
    App->>Dev: OTA Control {action:"begin", sizeBytes, sha256, version}
    Dev-->>App: {status:"receiving", progressPct:0}
    loop chunks
        App->>Dev: OTA Data (binary chunk, MTU-3 bytes)
        Dev-->>App: {status:"receiving", progressPct:N} (throttled)
    end
    Dev->>Dev: verify SHA-256 against manifest
    alt checksum ok
        Dev-->>App: {status:"verifying"}
        App->>Dev: OTA Control {action:"commit"}
        Dev->>Dev: esp_ota_set_boot_partition + reboot
        Dev-->>App: {status:"success", version}
    else checksum fails
        Dev-->>App: {status:"error", code:"sha_mismatch"}
        Note over Dev: previous partition remains active (rollback is implicit — new image never marked bootable)
    end
```

## Ride Recording Sequence

```mermaid
sequenceDiagram
    participant User
    participant UI as Dashboard UI
    participant RM as RideManager
    participant BLE as BLE Ride Data Char
    participant App as Mobile App

    User->>UI: press START
    UI->>RM: startRide()
    loop every sensor tick
        RM->>RM: update speed/distance/time/calories
        RM->>UI: RideSnapshot (60fps redraw)
        RM->>BLE: notify RideSnapshot JSON (1Hz)
        BLE-->>App: ride data
        App->>App: append to in-memory buffer
    end
    User->>UI: press STOP
    UI->>RM: stopRide()
    RM->>RM: persist ride summary (storage/)
    RM-->>App: final RideSnapshot (state:"idle")
    App->>App: persist full ride to Room/SwiftData (RideHistory)
```
