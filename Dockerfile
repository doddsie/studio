# Dockerfile for ddistudio - EtherCAT Master Interface
# Based on Ubuntu 24.04 with Qt6 and SOEM support

FROM ubuntu:24.04

# Prevent interactive prompts during package installation
ENV DEBIAN_FRONTEND=noninteractive

# Install system dependencies
RUN apt-get update && apt-get install -y \
    build-essential \
    cmake \
    git \
    pkg-config \
    libpcap-dev \
    # Qt6 dependencies
    qt6-base-dev \
    qt6-charts-dev \
    libqt6charts6-dev \
    # X11 for GUI
    libx11-dev \
    libxext-dev \
    libxrender-dev \
    libxkbcommon-x11-0 \
    libgl1-mesa-dev \
    # Network tools for EtherCAT
    net-tools \
    iproute2 \
    iputils-ping \
    ethtool \
    # Development tools
    gdb \
    vim \
    nano \
    sudo \
    && rm -rf /var/lib/apt/lists/*

# Create a non-root user for development
RUN useradd -m -s /bin/bash -G sudo developer && \
    echo "developer ALL=(ALL) NOPASSWD:ALL" >> /etc/sudoers

# Set working directory
WORKDIR /workspace

# Copy project files
COPY --chown=developer:developer . /workspace/

# Switch to developer user
USER developer

# Set environment variables for Qt
ENV QT_QPA_PLATFORM=xcb
ENV DISPLAY=host.docker.internal:0

# Expose any ports if needed (for remote debugging, etc.)
EXPOSE 22

# Default command
CMD ["/bin/bash"]
