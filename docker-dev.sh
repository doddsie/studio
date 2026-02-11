#!/bin/bash
# Helper script for Docker development environment

set -e

# Colors for output
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
RED='\033[0;31m'
NC='\033[0m' # No Color

echo -e "${GREEN}ddistudio Docker Development Environment${NC}"
echo "========================================"

# Check if Docker is running
if ! docker info > /dev/null 2>&1; then
    echo -e "${RED}Error: Docker is not running. Please start Docker Desktop.${NC}"
    exit 1
fi

# Check if XQuartz is installed (needed for GUI on macOS)
if [[ "$OSTYPE" == "darwin"* ]]; then
    if ! command -v xquartz &> /dev/null; then
        echo -e "${YELLOW}Warning: XQuartz not found. Installing via Homebrew...${NC}"
        brew install --cask xquartz
        echo -e "${YELLOW}Please log out and log back in for XQuartz to work properly.${NC}"
        echo -e "${YELLOW}Then run: xhost + and retry this script.${NC}"
        exit 1
    fi

    # Check if XQuartz is running
    if ! pgrep -x "Xquartz" > /dev/null; then
        echo -e "${YELLOW}Starting XQuartz...${NC}"
        open -a XQuartz
        sleep 2
    fi

    # Allow connections from Docker
    echo -e "${YELLOW}Allowing X11 connections from Docker...${NC}"
    xhost + localhost > /dev/null 2>&1 || true
fi

# Parse command line arguments
COMMAND=${1:-bash}

case "$COMMAND" in
    build)
        echo -e "${GREEN}Building Docker image...${NC}"
        docker-compose build
        ;;

    start)
        echo -e "${GREEN}Starting development container...${NC}"
        docker-compose up -d
        docker-compose exec ddistudio /bin/bash
        ;;

    stop)
        echo -e "${GREEN}Stopping development container...${NC}"
        docker-compose down
        ;;

    rebuild)
        echo -e "${GREEN}Rebuilding project inside container...${NC}"
        docker-compose exec ddistudio bash -c "rm -rf build && mkdir build && cd build && cmake .. && cmake --build ."
        ;;

    run)
        echo -e "${GREEN}Running ddistudio application...${NC}"
        docker-compose exec ddistudio bash -c "./build/ddistudio"
        ;;

    shell)
        echo -e "${GREEN}Opening shell in container...${NC}"
        docker-compose exec ddistudio /bin/bash
        ;;

    clean)
        echo -e "${GREEN}Cleaning build directory...${NC}"
        docker-compose exec ddistudio bash -c "rm -rf build"
        ;;

    logs)
        docker-compose logs -f
        ;;

    *)
        echo "Usage: ./docker-dev.sh [command]"
        echo ""
        echo "Commands:"
        echo "  build    - Build Docker image"
        echo "  start    - Start development container and open shell"
        echo "  stop     - Stop development container"
        echo "  rebuild  - Clean and rebuild project inside container"
        echo "  run      - Run the ddistudio application"
        echo "  shell    - Open a shell in running container"
        echo "  clean    - Clean build directory"
        echo "  logs     - Show container logs"
        echo ""
        echo "Example workflow:"
        echo "  ./docker-dev.sh build     # First time only"
        echo "  ./docker-dev.sh start     # Start container"
        echo "  ./docker-dev.sh rebuild   # Build the project"
        echo "  ./docker-dev.sh run       # Run the application"
        ;;
esac
