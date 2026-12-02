#!/bin/bash
# Build script for G4CMP with polaron scattering

set -e  # Exit on error

WORK_DIR="/Users/quantum/Documents/Hole_Mass_tensor_G4CMP"
cd "$WORK_DIR/library"

echo "========================================"
echo "G4CMP Polaron Scattering Build"
echo "========================================"

# Clean
echo ""
echo "[1/4] Cleaning old build..."
rm -rf build
mkdir -p build

# Configure
echo ""
echo "[2/4] Configuring with CMake..."
cd build

# Check if Geant4 is configured
if ! command -v geant4-config &> /dev/null; then
    echo "ERROR: Geant4 not found. Please run: source geant4make.sh"
    exit 1
fi

# Get Geant4 config
G4_CONFIG=$(geant4-config --libs 2>/dev/null || echo "")
if [ -z "$G4_CONFIG" ]; then
    echo "ERROR: Geant4 configuration failed"
    exit 1
fi

# Build with GNU Make (since CMake not in sandbox)
echo ""
echo "[3/4] Building with GNU Make..."
cd "$WORK_DIR/library"
make clean
make -j4

# Install
echo ""
echo "[4/4] Installing..."
make install

echo ""
echo "========================================"
echo "✓ BUILD COMPLETE"
echo "========================================"
echo ""
echo "Next step: Run test macro"
echo "  cd /Users/quantum/Documents/G4CMP_Mass_Hole_Tensor/G4CMP/examples/charge"
echo "  ./g4cmpSimulation -m /Users/quantum/Documents/Claude/Projects/Polaron\\ Downconversion/test_polaron_complete.mac"
