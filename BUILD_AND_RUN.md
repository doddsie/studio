# ddistudio - Quick Build and Run Guide

## Phase 2 Implementation Complete ✅

EtherCAT Master Core and Network Scanning are now fully integrated.

## Prerequisites

### 1. Install Qt 6

**Linux (Ubuntu/Debian):**
```bash
sudo apt install qt6-base-dev qt6-charts-dev cmake build-essential
```

**macOS (Homebrew):**
```bash
brew install qt@6 cmake
```

**Windows:**
- Download Qt 6 from https://www.qt.io/download

### 2. Install SOEM Library

```bash
cd ddistudio
git clone https://github.com/OpenEtherCATsociety/SOEM.git external/SOEM
```

### 3. Install Platform Dependencies

**Linux:**
```bash
sudo apt install libpcap-dev
```

**Windows:**
- Download and install Npcap from https://npcap.com/
- Install with "WinPcap compatibility mode" enabled

**macOS:**
- libpcap is already installed (built-in)

## Build

```bash
# From ddistudio directory
cmake -B build -S .
cmake --build build
```

For Release build:
```bash
cmake -B build -S . -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

## Run

### Linux / macOS

Requires root privileges for raw socket access:

```bash
sudo ./build/ddistudio
```

Or grant CAP_NET_RAW capability (Linux only):
```bash
sudo setcap cap_net_raw+ep ./build/ddistudio
./build/ddistudio
```

### Windows

Run as Administrator:
```cmd
.\build\Release\ddistudio.exe
```

Or right-click executable → Run as Administrator

## Quick Start Guide

### Step 1: Select Network Adapter
1. Launch ddistudio
2. Go to **Network → Select Adapter** (or use toolbar)
3. Choose the adapter connected to your EtherCAT network
4. Click OK

### Step 2: Scan Network
1. Go to **Network → Scan Network** (or press **Ctrl+S**)
2. Wait for scan to complete
3. View discovered slaves in the log window
4. Check status bar for slave count

### Step 3: Start Communication
1. Go to **Network → Start Communication** (or press **Ctrl+T**)
2. Wait for initialization and state transitions
3. Monitor log for "Cyclic communication started"
4. Status bar shows "Network: Operational"

### Step 4: Stop Communication
1. Go to **Network → Stop Communication** (or press **Ctrl+P**)
2. Communication stops and slaves return to safe state
3. Status bar shows "Network: Disconnected"

## Keyboard Shortcuts

- **Ctrl+S** - Scan Network
- **Ctrl+T** - Start Communication (T for sTart)
- **Ctrl+P** - Stop Communication (P for stoP)
- **Ctrl+Q** - Quit Application
- **F5** - Refresh

## Troubleshooting

### "No network adapters found"

**Linux:**
```bash
# Check if you have permissions
sudo ./build/ddistudio

# Or grant capabilities
sudo setcap cap_net_raw+ep ./build/ddistudio
```

**Windows:**
- Verify Npcap is installed
- Run as Administrator
- Check if adapter is enabled in Device Manager

**macOS:**
```bash
# Must run with sudo
sudo ./build/ddistudio
```

### "SOEM not found" during build

```bash
# Clone SOEM into external directory
git clone https://github.com/OpenEtherCATsociety/SOEM.git external/SOEM

# Rebuild
cmake -B build -S .
cmake --build build
```

### "No slaves found" during scan

1. Verify EtherCAT hardware is powered on
2. Check cable connections
3. Ensure correct network adapter is selected
4. Try scanning again
5. Check if slaves have valid firmware

### Application crashes on scan

1. Ensure you have root/admin privileges
2. Verify SOEM is properly built
3. Check that WinPcap/Npcap is installed (Windows)
4. Try with a different network adapter

### Working counter mismatch

- Normal during testing
- Indicates communication issues
- Check cable connections
- Verify slave power
- Look for electromagnetic interference

## Testing Without Hardware

The application can be built and run without EtherCAT hardware:

1. Build without SOEM (comment out git clone step)
2. Application shows dummy adapter and slave
3. All UI features work
4. Useful for development and testing

## Log Messages

The main window log shows:
- Adapter selection
- Scan progress and results
- Slave discovery details (position, name, vendor ID, product code)
- Initialization steps
- State transitions
- Communication status
- Errors and warnings

## Status Bar

Shows two items:
1. **Left**: Current operation or adapter name
2. **Right**: Network state (Disconnected, Scanning, Scanned, Operational, etc.)

## What Works in Phase 2

✅ Network adapter selection
✅ Network scanning
✅ Slave discovery
✅ EtherCAT master initialization
✅ State machine control (INIT→PREOP→SAFEOP→OP)
✅ Cyclic PDO communication
✅ Working counter monitoring
✅ Error handling and logging
✅ Multi-platform support (Linux, Windows, macOS)

## What's Coming in Phase 3

- Slave list widget (table/tree view)
- Visual slave state indicators
- Slave detail view
- Selection and context menu
- Auto-refresh during communication

## Need Help?

- Check README.md for detailed information
- Review PHASE2_COMPLETE.md for technical details
- Check logs in the application window
- Verify hardware connections

## Support

For issues or questions:
- Check documentation in README.md
- Review error messages in application log
- Ensure all prerequisites are installed
- Verify hardware connections

---

**Current Version**: 1.0.0
**Phase**: 2 - EtherCAT Master Core ✅
**Next Phase**: 3 - Slave List Display
