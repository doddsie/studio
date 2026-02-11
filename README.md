# ddistudio - EtherCAT Master Interface

**Version 1.0.0 - Complete Edition**

A professional Qt6-based GUI application for controlling and monitoring EtherCAT networks using the SOEM 2.0 (Simple Open EtherCAT Master) library.

## ✨ Features

### Core Functionality
- ✅ Network scanning and slave discovery
- ✅ Real-time PDO (Process Data Object) monitoring
- ✅ Slave state visualization and control
- ✅ SDO (Service Data Object) read/write operations
- ✅ CoE (CAN over EtherCAT) object dictionary browser
- ✅ Configuration management with JSON export/import
- ✅ ESI file parser (ETG.2000 compliant)

### Advanced Features
- ✅ Distributed Clocks (DC) configuration with nanosecond precision
- ✅ Custom PDO mapping editor
- ✅ Network topology visualization (3 layout modes)
- ✅ Performance profiler with jitter analysis
- ✅ Comprehensive diagnostics and error logging
- ✅ Working counter monitoring
- ✅ State change history tracking
- ✅ Network statistics dashboard

## 📋 Platform Support

| Platform | EtherCAT Support | Build Method | Notes |
|----------|------------------|--------------|-------|
| **Linux** | ✅ Full | Native or Docker | Recommended for production |
| **Windows** | ✅ Full | Native | Requires Npcap |
| **macOS** | ⚠️ UI Only | Native | SOEM not supported - use Docker for EtherCAT |
| **Docker** | ✅ Full | Docker Compose | Cross-platform development |

> **Important**: SOEM (EtherCAT functionality) **only builds on Windows and Linux**. macOS can build the UI in testing mode, but requires Docker for actual EtherCAT communication.

---

## 🚀 Quick Start (Recommended: Docker)

The easiest way to get started on **any platform** (including macOS):

```bash
# Build the Docker image
./docker-dev.sh build

# Start the container
./docker-dev.sh start

# Build inside container
./docker-dev.sh shell
cd build && cmake .. && cmake --build .

# Run the application (requires X11)
./docker-dev.sh run
```

See [Docker Build Instructions](#-docker-build-recommended) for detailed setup.

---

## 📦 Requirements

### Build Dependencies

| Dependency | Version | Purpose |
|------------|---------|---------|
| **CMake** | 3.20+ | Build system |
| **Qt 6** | 6.4+ | GUI framework |
| **C++17** | - | Compiler standard |
| **SOEM** | 2.0.0 | EtherCAT library (Windows/Linux only) |

### Runtime Dependencies

| Platform | Requirements |
|----------|-------------|
| **Linux** | libpcap, raw socket access (sudo or CAP_NET_RAW) |
| **Windows** | Npcap driver (WinPcap compatibility mode) |
| **macOS** | None (UI testing mode only) |
| **Docker** | Docker, Docker Compose, X11 server (for GUI) |

---

## 🐳 Docker Build (Recommended)

### Why Docker?
- ✅ Works on **all platforms** (Linux, Windows, macOS)
- ✅ Pre-configured environment with all dependencies
- ✅ Full SOEM support on macOS via Linux container
- ✅ Consistent build environment
- ✅ No local Qt or SOEM installation needed

### Prerequisites

1. **Install Docker Desktop**:
   - Linux: `sudo apt install docker.io docker-compose`
   - macOS: Download from [docker.com](https://www.docker.com/products/docker-desktop)
   - Windows: Download from [docker.com](https://www.docker.com/products/docker-desktop)

2. **Install X11 Server** (for GUI display):
   - **macOS**: Install [XQuartz](https://www.xquartz.org/)
   - **Windows**: Install [VcXsrv](https://sourceforge.net/projects/vcxsrv/) or [Xming](http://www.straightrunning.com/XmingNotes/)
   - **Linux**: X11 is pre-installed

### Setup X11 Forwarding

#### macOS (XQuartz)
```bash
# Start XQuartz
open -a XQuartz

# In XQuartz preferences:
# - Security tab: Enable "Allow connections from network clients"
# - Restart XQuartz

# Allow Docker to connect
xhost + localhost
```

#### Windows (VcXsrv)
```bash
# Start VcXsrv with these settings:
# - Display number: 0
# - Start no client
# - Disable access control: ✓
```

#### Linux
```bash
# Allow Docker to connect to X server
xhost +local:docker
```

### Build Steps

```bash
# 1. Clone the repository
git clone <repository-url>
cd ddistudio

# 2. Build Docker image
./docker-dev.sh build

# 3. Start the container
./docker-dev.sh start

# 4. Build the application (first time)
./docker-dev.sh shell
cd build && cmake .. && cmake --build .
exit

# 5. Run the application
./docker-dev.sh run
```

### Docker Helper Script

The `docker-dev.sh` script provides convenient commands:

```bash
./docker-dev.sh build      # Build Docker image
./docker-dev.sh start      # Start container (background)
./docker-dev.sh stop       # Stop container
./docker-dev.sh shell      # Open shell in container
./docker-dev.sh run        # Run ddistudio GUI
./docker-dev.sh rebuild    # Clean rebuild
```

### Docker Troubleshooting

**GUI doesn't appear:**
```bash
# macOS: Ensure XQuartz is running
open -a XQuartz
xhost + localhost

# Windows: Ensure VcXsrv is running
# Check DISPLAY variable in container:
docker-compose exec ddistudio echo $DISPLAY
```

**Permission denied:**
```bash
# Make script executable
chmod +x docker-dev.sh
```

**Container won't start:**
```bash
# Check Docker is running
docker ps

# Rebuild container
./docker-dev.sh rebuild
```

---

## 🐧 Linux Build (Native)

### Prerequisites

```bash
# Ubuntu/Debian
sudo apt update
sudo apt install -y \
    build-essential \
    cmake \
    qt6-base-dev \
    qt6-charts-dev \
    libqt6xml6 \
    libpcap-dev \
    git

# Fedora/RHEL
sudo dnf install -y \
    gcc-c++ \
    cmake \
    qt6-qtbase-devel \
    qt6-qtcharts-devel \
    libpcap-devel \
    git
```

### Install SOEM

```bash
# Clone SOEM 2.0.0
git clone --branch v2.0.0 https://github.com/OpenEtherCATsociety/SOEM.git external/SOEM
```

### Build

```bash
# Configure
cmake -B build -S . -DCMAKE_BUILD_TYPE=Release

# Build
cmake --build build -j$(nproc)

# Optional: Install system-wide
sudo cmake --install build
```

### Run

```bash
# Option 1: Run with sudo (simple but not recommended)
sudo ./build/ddistudio

# Option 2: Grant CAP_NET_RAW capability (recommended)
sudo setcap cap_net_raw+ep ./build/ddistudio
./build/ddistudio
```

### Linux Tips

- Disable NetworkManager on EtherCAT interface:
  ```bash
  sudo nmcli device set eth0 managed no
  ```
- Find network adapters:
  ```bash
  ip link show
  ```
- Check capabilities:
  ```bash
  getcap ./build/ddistudio
  ```

---

## 🪟 Windows Build (Native)

### Prerequisites

1. **Install Visual Studio 2019 or newer** with C++ support
2. **Install CMake**: Download from [cmake.org](https://cmake.org/download/)
3. **Install Qt 6**:
   - Download from [qt.io](https://www.qt.io/download)
   - Install Qt 6.4 or newer
   - Select: Qt Charts, Qt Core, Qt GUI, Qt Widgets, Qt XML
4. **Install Npcap**:
   - Download from [npcap.com](https://npcap.com/)
   - **Important**: Install in **WinPcap compatibility mode**

### Install SOEM

```cmd
REM Clone SOEM 2.0.0
git clone --branch v2.0.0 https://github.com/OpenEtherCATsociety/SOEM.git external\SOEM
```

### Build

```cmd
REM Open "Developer Command Prompt for Visual Studio"

REM Set Qt path (adjust version/path as needed)
set Qt6_DIR=C:\Qt\6.5.0\msvc2019_64

REM Configure
cmake -B build -S . -DCMAKE_PREFIX_PATH=%Qt6_DIR%

REM Build
cmake --build build --config Release

REM Run
.\build\Release\ddistudio.exe
```

### Alternative: Qt Creator

1. Open `CMakeLists.txt` in Qt Creator
2. Configure project with MSVC kit
3. Build → Build All
4. Run → Run

### Windows Tips

- Run as Administrator for best results
- Use Device Manager to find network adapter names
- Ensure Npcap is installed in WinPcap compatibility mode
- Add Qt bin directory to PATH if DLLs are not found

---

## 🍎 macOS Build (UI Testing Mode)

> ⚠️ **Note**: SOEM does not support macOS. You can build the UI for testing, but **use Docker for actual EtherCAT functionality**.

### Prerequisites

```bash
# Install Homebrew (if not installed)
/bin/bash -c "$(curl -fsSL https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh)"

# Install dependencies
brew install qt@6 cmake
```

### Build (UI Only)

```bash
# Configure (SOEM will be disabled automatically)
cmake -B build -S . \
    -DCMAKE_PREFIX_PATH=$(brew --prefix qt@6)

# Build
cmake --build build

# Run
./build/ddistudio
```

### What Works on macOS?

✅ **Available (UI Testing Mode)**:
- Complete UI and all dialogs
- Configuration file management (JSON, ESI)
- Topology visualization
- All menus and navigation
- No actual hardware required

❌ **Not Available**:
- EtherCAT network scanning
- Real hardware communication
- PDO/SDO live operations
- Working counter monitoring

### For Full EtherCAT on macOS: Use Docker

```bash
# Use Docker for complete functionality
./docker-dev.sh build
./docker-dev.sh run
```

---

## 🎮 Usage

### Getting Started

1. **Launch the application**:
   ```bash
   # Linux
   ./build/ddistudio

   # Windows
   .\build\Release\ddistudio.exe

   # macOS (UI only)
   ./build/ddistudio

   # Docker
   ./docker-dev.sh run
   ```

2. **Select Network Adapter**:
   - Menu: `Network → Select Adapter`
   - Choose your EtherCAT network interface

3. **Scan for Slaves**:
   - Menu: `Network → Scan Network` (Ctrl+S)
   - Or click "Scan" toolbar button
   - View discovered slaves in the main list

4. **Start Communication**:
   - Menu: `Network → Start Communication` (Ctrl+T)
   - Or click "Start" toolbar button
   - Slaves will transition to operational state

### Features Overview

| Feature | Menu Path | Keyboard | Description |
|---------|-----------|----------|-------------|
| **Scan Network** | Network → Scan | Ctrl+S | Discover EtherCAT slaves |
| **Start Comm** | Network → Start | Ctrl+T | Begin cyclic communication |
| **Stop Comm** | Network → Stop | Ctrl+P | Stop communication |
| **Config Manager** | Network → Configuration | Ctrl+M | Manage configurations |
| **PDO Monitor** | Tools → PDO Monitor | - | Real-time process data |
| **SDO Browser** | Tools → SDO Browser | - | Object dictionary access |
| **PDO Mapping** | Tools → PDO Mapping | - | Customize PDO layout |
| **DC Config** | Tools → Distributed Clocks | - | Sync configuration |
| **Diagnostics** | Tools → Diagnostics | - | Error logs & statistics |
| **Topology View** | View → Network Topology | - | Graphical network view |
| **Performance** | View → Performance Profiler | - | Cycle time analysis |

---

## 📁 Project Structure

```
ddistudio/
├── CMakeLists.txt              # Root build configuration
├── README.md                   # This file
├── Dockerfile                  # Docker image definition
├── docker-compose.yml          # Docker Compose configuration
├── docker-dev.sh              # Docker helper script
│
├── src/                        # Source code
│   ├── main.cpp               # Application entry point
│   ├── mainwindow.h/cpp/ui    # Main window
│   │
│   ├── ethercat/              # EtherCAT components
│   │   ├── ethercatmaster.h/cpp    # SOEM wrapper
│   │   ├── networkscanner.h/cpp    # Network scanning
│   │   ├── slaveinfo.h/cpp         # Slave data structures
│   │   ├── pdoentry.h/cpp          # PDO definitions
│   │   └── sdoentry.h/cpp          # SDO definitions
│   │
│   ├── ui/                    # User interface components
│   │   ├── adapterselectdialog.h/cpp
│   │   ├── slavelistwidget.h/cpp
│   │   ├── slavedetaildialog.h/cpp
│   │   ├── pdomonitor.h/cpp
│   │   ├── sdobrowser.h/cpp
│   │   ├── configdialog.h/cpp
│   │   ├── diagnosticwidget.h/cpp
│   │   ├── pdomappingeditor.h/cpp
│   │   ├── dcconfigdialog.h/cpp
│   │   ├── topologyview.h/cpp
│   │   └── performanceprofiler.h/cpp
│   │
│   ├── config/                # Configuration management
│   │   ├── networkconfig.h
│   │   ├── configmanager.h/cpp
│   │   └── esiparser.h/cpp
│   │
│   └── models/                # Data models (MVC)
│       ├── slavelistmodel.h/cpp
│       ├── pdomodel.h/cpp
│       └── sdobrowsermodel.h/cpp
│
├── resources/                 # Application resources
│   ├── icons/                # Icon files
│   └── resources.qrc         # Qt resource file
│
└── external/                 # External libraries
    └── SOEM/                # SOEM 2.0 (git submodule)
```

---

## 🔧 Troubleshooting

### Build Issues

**"Qt6 not found"**:
```bash
# Linux
export CMAKE_PREFIX_PATH=/usr/lib/qt6

# macOS
export CMAKE_PREFIX_PATH=$(brew --prefix qt@6)

# Windows
set CMAKE_PREFIX_PATH=C:\Qt\6.5.0\msvc2019_64
```

**"SOEM not found"**:
```bash
# Clone SOEM into external directory
git clone --branch v2.0.0 https://github.com/OpenEtherCATsociety/SOEM.git external/SOEM

# Or specify custom path
cmake -DSOEM_DIR=/path/to/soem -B build -S .
```

**macOS: "DOMAIN macro conflict"**:
- This is fixed in the code (renamed to SDO_DOMAIN)
- Update to latest version if you see this error

### Runtime Issues

**"No network adapters found"**:
- **Linux**: Run with `sudo` or grant `CAP_NET_RAW` capability
- **Windows**: Verify Npcap is installed
- **Docker**: Ensure container has `--privileged` flag

**No slaves detected**:
1. Verify EtherCAT hardware is connected and powered
2. Check correct network adapter is selected
3. Ensure cable connections are secure
4. Try scanning multiple times
5. Check slave power LEDs are on

**GUI doesn't appear (Docker)**:
```bash
# macOS
open -a XQuartz
xhost + localhost

# Linux
xhost +local:docker

# Windows
# Ensure VcXsrv is running with "Disable access control" checked
```

**Application crashes on startup**:
```bash
# Check shared libraries (Linux)
ldd ./build/ddistudio

# Check Qt plugins
export QT_DEBUG_PLUGINS=1
./build/ddistudio
```

---

## 📊 Performance Tips

### For Best Real-Time Performance

1. **Dedicated Network Interface**: Use a dedicated Ethernet adapter for EtherCAT
2. **Disable Network Manager** (Linux):
   ```bash
   sudo nmcli device set eth0 managed no
   ```
3. **CPU Affinity**: Pin application to specific CPU cores
4. **Real-time Priority**: Use `chrt` for real-time scheduling (Linux)
5. **Cycle Time**: Use appropriate cycle time (1ms typical for industrial)

---

## 🧪 Development

### Build Types

```bash
# Debug (with symbols)
cmake -DCMAKE_BUILD_TYPE=Debug -B build -S .

# Release (optimized)
cmake -DCMAKE_BUILD_TYPE=Release -B build -S .

# Release with debug info
cmake -DCMAKE_BUILD_TYPE=RelWithDebInfo -B build -S .
```

### Code Style

- Follow existing C++17 style
- Use Qt naming conventions for Qt-derived classes
- Document public APIs with Doxygen comments
- Keep functions focused and testable

---

## 📝 License

[Specify your license here]

---

## 🙏 Acknowledgments

- **SOEM** - Simple Open EtherCAT Master by [OpenEtherCATsociety](https://github.com/OpenEtherCATsociety/SOEM)
- **Qt** - Cross-platform application framework by [The Qt Company](https://www.qt.io/)

---

## 📧 Contact & Support

- **Issues**: [Create an issue on GitHub]
- **Discussions**: [GitHub Discussions]
- **Email**: [Your email]

---

## 🎯 Project Status

**Current Version**: 1.0.0 - Complete Edition

✅ All 8 development phases complete
✅ Additional features implemented
✅ Production ready
✅ Fully documented

**Binary Size**: ~1.6MB (Linux/Docker), ~1.5MB (macOS UI)
**Source Files**: 46 files
**Lines of Code**: ~10,000+
