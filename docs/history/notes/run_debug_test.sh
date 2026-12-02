#!/bin/bash
# Quick test with debug output capture

set -e

echo "=========================================="
echo "Building G4CMP with debug output..."
echo "=========================================="
cd /Users/quantum/Documents/Hole_Mass_tensor_G4CMP/library
make clean > /dev/null
make -j4 > /dev/null
make install > /dev/null
echo "✓ Build complete"

echo ""
echo "=========================================="
echo "Running test with debug output..."
echo "=========================================="

OUTPUT_FILE="/Users/quantum/Documents/Claude/Projects/Polaron\ Downconversion/debug_output.log"

cd /Users/quantum/Documents/G4CMP_Mass_Hole_Tensor/G4CMP/examples/charge
./g4cmpSimulation -m /Users/quantum/Documents/Claude/Projects/Polaron\ Downconversion/test_polaron_complete.mac > "$OUTPUT_FILE" 2>&1

echo "✓ Test complete - output saved to:"
echo "  $OUTPUT_FILE"

echo ""
echo "=========================================="
echo "QUICK ANALYSIS"
echo "=========================================="

echo ""
echo "1. GetMeanFreePath calls:"
grep -c "GetMeanFreePath Call" "$OUTPUT_FILE" && echo "   ✓ Found GetMeanFreePath entries" || echo "   ✗ NO GetMeanFreePath entries!"

echo ""
echo "2. Polaron detection:"
POLARON_YES=$(grep -c "Is Polaron? YES" "$OUTPUT_FILE" || true)
POLARON_NO=$(grep -c "Is Polaron? NO" "$OUTPUT_FILE" || true)
echo "   Polaron YES: $POLARON_YES"
echo "   Polaron NO:  $POLARON_NO"

echo ""
echo "3. PostStepDoIt calls:"
grep -c "PostStepDoIt CALLED" "$OUTPUT_FILE" && echo "   ✓ PostStepDoIt was called" || echo "   ✗ NO PostStepDoIt calls!"

echo ""
echo "4. Energy loss events:"
ENERGY_LOSS=$(grep -c "ENERGY LOSS" "$OUTPUT_FILE" || true)
echo "   Total energy loss events: $ENERGY_LOSS"

echo ""
echo "5. Track status:"
TRACK_ALIVE=$(grep -c "TRACK ALIVE" "$OUTPUT_FILE" || true)
TRACK_KILLED=$(grep -c "TRACK KILLED" "$OUTPUT_FILE" || true)
echo "   Track alive: $TRACK_ALIVE"
echo "   Track killed: $TRACK_KILLED"

echo ""
echo "=========================================="
echo "Full output file for inspection:"
echo "=========================================="
echo ""
echo "View entire log:"
echo "  cat \"$OUTPUT_FILE\""
echo ""
echo "Search for patterns:"
echo "  grep 'GetMeanFreePath' \"$OUTPUT_FILE\""
echo "  grep 'PostStepDoIt' \"$OUTPUT_FILE\""
echo "  grep 'ENERGY LOSS' \"$OUTPUT_FILE\""
echo ""
