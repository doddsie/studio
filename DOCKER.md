# Docker Development Environment

This guide explains how to develop ddistudio in a Linux Docker container on macOS.

## Why Docker?

- **SOEM Compatibility**: SOEM (Simple Open EtherCAT Master) requires Linux for full functionality
- **Consistent Environment**: Same development environment across all machines
- **EtherCAT Access**: Privileged container mode allows raw socket access for EtherCAT

## Prerequisites

### 1. Install Docker Desktop
```bash
brew install --cask docker
```

### 2. Install XQuartz (for GUI)
```bash
brew install --cask xquartz
```

**Important**: After installing XQuartz:
1. Log out and log back in (or restart)
2. Launch XQuartz: `open -a XQuartz`
3. In XQuartz preferences (XQuartz → Preferences):
   - Go to "Security" tab
   - Check "Allow connections from network clients"
4. Close and reopen XQuartz

### 3. Allow X11 Connections
```bash
xhost + localhost
```

## Quick Start

### 1. Build Docker Image
```bash
./docker-dev.sh build
```

This creates an Ubuntu 24.04 container with:
- Qt6 and dependencies
- CMake and build tools
- SOEM with Linux support
- Development tools

### 2. Start Development Container
```bash
./docker-dev.sh start
```

This starts the container and opens a shell inside it.

### 3. Build the Project (Inside Container)
```bash
./docker-dev.sh rebuild
```

Or manually inside the container:
```bash
rm -rf build
mkdir build
cd build
cmake ..
cmake --build .
```

### 4. Run the Application
```bash
./docker-dev.sh run
```

Or manually:
```bash
./build/ddistudio
```

The GUI window should appear on your macOS desktop!

## Development Workflow

### Option A: Using Helper Script (Recommended)

```bash
# Build image (first time only)
./docker-dev.sh build

# Start container
./docker-dev.sh start

# In another terminal, rebuild project
./docker-dev.sh rebuild

# Run application
./docker-dev.sh run
```

### Option B: Using Docker Compose

```bash
# Start container in background
docker-compose up -d

# Open shell
docker-compose exec ddistudio bash

# Inside container:
cd build
cmake ..
make
./ddistudio
```

### Option C: Direct Docker

```bash
# Build image
docker build -t ddistudio .

# Run with GUI support
docker run -it --rm \
  --privileged \
  --network host \
  -e DISPLAY=host.docker.internal:0 \
  -v $(pwd):/workspace \
  ddistudio bash
```

## Available Commands

| Command | Description |
|---------|-------------|
| `./docker-dev.sh build` | Build Docker image |
| `./docker-dev.sh start` | Start container and open shell |
| `./docker-dev.sh stop` | Stop container |
| `./docker-dev.sh rebuild` | Clean and rebuild project |
| `./docker-dev.sh run` | Run the application |
| `./docker-dev.sh shell` | Open another shell in running container |
| `./docker-dev.sh clean` | Clean build directory |
| `./docker-dev.sh logs` | Show container logs |

## Code Editing

Your source code is mounted as a volume in the container at `/workspace`. This means:

- ✅ Edit code on macOS with your favorite editor (VS Code, etc.)
- ✅ Changes are immediately visible inside the container
- ✅ No need to rebuild Docker image when code changes
- ✅ Build artifacts are saved on your macOS filesystem

## Troubleshooting

### GUI Not Appearing

1. **Check XQuartz is running**:
   ```bash
   pgrep -x Xquartz
   ```

2. **Allow X11 connections**:
   ```bash
   xhost + localhost
   ```

3. **Restart XQuartz**:
   ```bash
   pkill Xquartz
   open -a XQuartz
   ```

4. **Check DISPLAY variable inside container**:
   ```bash
   echo $DISPLAY
   # Should show: host.docker.internal:0
   ```

### Permission Errors

If you get permission errors for network access:
```bash
# Inside container, run with sudo
sudo ./build/ddistudio
```

### Build Errors

If CMake can't find Qt6:
```bash
# Inside container
apt-get update
apt-get install -y qt6-base-dev qt6-charts-dev
```

### SOEM Not Working

1. **Check SOEM is enabled**:
   ```bash
   # Inside build directory
   grep "SOEM available: YES" CMakeCache.txt
   ```

2. **Verify privileged mode**:
   The container must run with `--privileged` for raw socket access.

3. **List network interfaces**:
   ```bash
   ip link show
   ```

## EtherCAT Hardware Testing

To test with real EtherCAT hardware:

1. **Connect EtherCAT adapter to your Mac**

2. **Verify it's visible in container**:
   ```bash
   docker-compose exec ddistudio ip link show
   ```

3. **Run with sudo** (required for raw sockets):
   ```bash
   docker-compose exec ddistudio sudo ./build/ddistudio
   ```

4. **Select the network adapter** from Tools → Select Adapter

## Performance Notes

- **GUI performance**: XQuartz adds some latency compared to native macOS
- **Network performance**: Should be near-native for EtherCAT
- **Build performance**: Slightly slower than native due to virtualization

## Alternative: Visual Studio Code Remote Containers

You can also use VS Code's Remote Containers extension:

1. Install "Dev Containers" extension in VS Code
2. Open project folder
3. Click "Reopen in Container"
4. VS Code will build and connect to the container automatically

Create `.devcontainer/devcontainer.json`:
```json
{
  "name": "ddistudio",
  "dockerComposeFile": "../docker-compose.yml",
  "service": "ddistudio",
  "workspaceFolder": "/workspace",
  "extensions": [
    "ms-vscode.cpptools",
    "ms-vscode.cmake-tools"
  ]
}
```

## Clean Up

Remove all Docker artifacts:
```bash
# Stop and remove container
./docker-dev.sh stop

# Remove image
docker rmi ddistudio

# Remove build directory
rm -rf build
```

## Next Steps

Once Docker is set up:
1. ✅ SOEM will work with Linux support
2. ✅ Test Phase 4 PDO monitoring with real data
3. ✅ Continue to Phase 5: SDO Operations
4. ✅ Test with real EtherCAT hardware when available
