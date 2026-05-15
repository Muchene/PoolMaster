#!/bin/bash

# Build script for Pool Shot Predictor C++ version
# This script provides an easy way to build the project with different configurations

set -e  # Exit on any error

# Default values
BUILD_TYPE="Release"
BUILD_DIR="build"
CLEAN_BUILD=false
INSTALL_DEPS=false
VERBOSE=false
USE_CMAKE=true

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

# Function to print colored output
print_info() {
    echo -e "${BLUE}[INFO]${NC} $1"
}

print_success() {
    echo -e "${GREEN}[SUCCESS]${NC} $1"
}

print_warning() {
    echo -e "${YELLOW}[WARNING]${NC} $1"
}

print_error() {
    echo -e "${RED}[ERROR]${NC} $1"
}

# Function to show usage
show_help() {
    cat << EOF
Usage: $0 [OPTIONS]

Build script for Pool Shot Predictor C++ version

OPTIONS:
    -h, --help          Show this help message
    -d, --debug         Build debug version (default: release)
    -c, --clean         Clean build directory before building
    -i, --install-deps  Install dependencies (requires sudo)
    -v, --verbose       Verbose output during build
    -m, --makefile      Use Makefile instead of CMake
    --build-dir DIR     Specify build directory (default: build)

EXAMPLES:
    $0                  # Build release version with CMake
    $0 -d              # Build debug version
    $0 -c -v           # Clean build with verbose output
    $0 -i              # Install dependencies and build
    $0 -m              # Build using Makefile instead of CMake

EOF
}

# Function to check if command exists
command_exists() {
    command -v "$1" >/dev/null 2>&1
}

# Function to detect OS
detect_os() {
    if [[ "$OSTYPE" == "linux-gnu"* ]]; then
        if command_exists apt-get; then
            echo "debian"
        elif command_exists yum; then
            echo "redhat"
        elif command_exists pacman; then
            echo "arch"
        else
            echo "linux"
        fi
    elif [[ "$OSTYPE" == "darwin"* ]]; then
        echo "macos"
    elif [[ "$OSTYPE" == "msys" || "$OSTYPE" == "win32" ]]; then
        echo "windows"
    else
        echo "unknown"
    fi
}

# Function to install dependencies
install_dependencies() {
    local os=$(detect_os)
    print_info "Detected OS: $os"
    
    case $os in
        "debian")
            print_info "Installing dependencies using apt-get..."
            sudo apt-get update
            sudo apt-get install -y build-essential cmake pkg-config
            sudo apt-get install -y libopencv-dev
            ;;
        "redhat")
            print_info "Installing dependencies using yum..."
            sudo yum groupinstall -y "Development Tools"
            sudo yum install -y cmake pkgconfig
            sudo yum install -y opencv-devel
            ;;
        "arch")
            print_info "Installing dependencies using pacman..."
            sudo pacman -S --needed base-devel cmake pkgconf
            sudo pacman -S --needed opencv
            ;;
        "macos")
            if command_exists brew; then
                print_info "Installing dependencies using Homebrew..."
                brew install cmake pkg-config opencv
            else
                print_error "Homebrew not found. Please install Homebrew or install dependencies manually."
                exit 1
            fi
            ;;
        *)
            print_warning "Automatic dependency installation not supported for your OS."
            print_info "Please install the following packages manually:"
            print_info "  - C++ compiler (gcc/clang)"
            print_info "  - CMake (3.10+)"
            print_info "  - OpenCV development libraries"
            print_info "  - pkg-config"
            ;;
    esac
}

# Function to check dependencies
check_dependencies() {
    print_info "Checking dependencies..."
    
    local missing_deps=()
    
    if ! command_exists cmake && $USE_CMAKE; then
        missing_deps+=("cmake")
    fi
    
    if ! command_exists pkg-config; then
        missing_deps+=("pkg-config")
    fi
    
    if ! command_exists g++ && ! command_exists clang++; then
        missing_deps+=("C++ compiler (g++ or clang++)")
    fi
    
    # Check OpenCV
    if ! pkg-config --exists opencv4 && ! pkg-config --exists opencv; then
        missing_deps+=("opencv (development libraries)")
    fi
    
    if [ ${#missing_deps[@]} -gt 0 ]; then
        print_error "Missing dependencies:"
        for dep in "${missing_deps[@]}"; do
            echo "  - $dep"
        done
        print_info "Run with -i/--install-deps to install automatically, or install manually."
        return 1
    fi
    
    print_success "All dependencies found!"
    return 0
}

# Function to build with CMake
build_cmake() {
    print_info "Building with CMake..."
    
    if $CLEAN_BUILD && [ -d "$BUILD_DIR" ]; then
        print_info "Cleaning build directory..."
        rm -rf "$BUILD_DIR"
    fi
    
    mkdir -p "$BUILD_DIR"
    cd "$BUILD_DIR"
    
    local cmake_args="-DCMAKE_BUILD_TYPE=$BUILD_TYPE"
    if [ "$BUILD_TYPE" = "Debug" ]; then
        cmake_args="$cmake_args -DBUILD_DEBUG=ON"
    fi
    
    print_info "Configuring project..."
    if $VERBOSE; then
        cmake .. $cmake_args
    else
        cmake .. $cmake_args > /dev/null
    fi
    
    print_info "Compiling..."
    local make_args="-j$(nproc 2>/dev/null || sysctl -n hw.ncpu 2>/dev/null || echo 4)"
    if $VERBOSE; then
        make $make_args
    else
        make $make_args > /dev/null
    fi
    
    cd ..
}

# Function to build with Makefile
build_makefile() {
    print_info "Building with Makefile..."
    
    if $CLEAN_BUILD; then
        print_info "Cleaning..."
        make clean > /dev/null 2>&1 || true
    fi
    
    local target="release"
    if [ "$BUILD_TYPE" = "Debug" ]; then
        target="debug"
    fi
    
    print_info "Compiling..."
    if $VERBOSE; then
        make $target
    else
        make $target > /dev/null
    fi
}

# Parse command line arguments
while [[ $# -gt 0 ]]; do
    case $1 in
        -h|--help)
            show_help
            exit 0
            ;;
        -d|--debug)
            BUILD_TYPE="Debug"
            shift
            ;;
        -c|--clean)
            CLEAN_BUILD=true
            shift
            ;;
        -i|--install-deps)
            INSTALL_DEPS=true
            shift
            ;;
        -v|--verbose)
            VERBOSE=true
            shift
            ;;
        -m|--makefile)
            USE_CMAKE=false
            shift
            ;;
        --build-dir)
            BUILD_DIR="$2"
            shift 2
            ;;
        *)
            print_error "Unknown option: $1"
            show_help
            exit 1
            ;;
    esac
done

# Main execution
main() {
    print_info "Pool Shot Predictor C++ Build Script"
    print_info "Build type: $BUILD_TYPE"
    print_info "Build system: $(if $USE_CMAKE; then echo "CMake"; else echo "Makefile"; fi)"
    
    # Install dependencies if requested
    if $INSTALL_DEPS; then
        install_dependencies
    fi
    
    # Check dependencies
    if ! check_dependencies; then
        exit 1
    fi
    
    # Build project
    if $USE_CMAKE; then
        build_cmake
        EXECUTABLE="$BUILD_DIR/PoolShotPredictor"
    else
        build_makefile
        EXECUTABLE="./PoolShotPredictor"
    fi
    
    # Check if build was successful
    if [ -f "$EXECUTABLE" ]; then
        print_success "Build completed successfully!"
        print_info "Executable location: $EXECUTABLE"
        
        # Show usage info
        echo
        print_info "Usage examples:"
        echo "  $EXECUTABLE                           # Use default video path"
        echo "  $EXECUTABLE video/sample.mp4          # Process specific video"
        echo "  $EXECUTABLE --help                    # Show help (not implemented yet)"
    else
        print_error "Build failed - executable not found!"
        exit 1
    fi
}

# Run main function
main