#!/bin/bash
# run_all.sh: data and figures for the thesis verification (docs/NEXT.md)
#
# Usage:  docs/verification/run_all.sh BUILD_TESTS_DIR [suffix]
#   BUILD_TESTS_DIR  directory holding the verifyPolaron binary (the tests/
#                    directory of a G4CMP build with BUILD_G4CMP_TESTS=ON)
#   suffix           any non-empty value: write <ID>_g4-<version>.csv (use it
#                    for the second Geant4 version), and skip the figures
#
# Before running: source the Geant4 environment (geant4.sh) and G4CMP's
# g4cmp_env.sh (or set G4LATTICEDATA to the CrystalMaps directory).
# Run from anywhere; data go to docs/verification/data.
#
# 20261202  I. Hernandez

set -e
here=$(cd "$(dirname "$0")" && pwd)
repo=$(cd "$here/../.." && pwd)
bin="$1"
[ -x "$bin/verifyPolaron" ] || { echo "No verifyPolaron in '$bin'"; exit 1; }

export G4CMP_COMMIT=$(git -C "$repo" rev-parse --short HEAD)
[ -n "$G4LATTICEDATA" ] || export G4LATTICEDATA="$repo/CrystalMaps"
if [ -n "$2" ]; then export G4CMP_VERIFY_SUFFIX=1; else unset G4CMP_VERIFY_SUFFIX; fi

mkdir -p "$here/data" "$here/figures" "$here/logs"
for mode in H1 H2 P S1 S2 S3; do
  echo "== verifyPolaron $mode"
  ( cd "$bin" && ./verifyPolaron $mode -d "$here/data" ) > "$here/logs/$mode${2:+_$2}.log" 2>&1
done

# Independent Python MC of the LO cascade (reference for P1-P3)
if [ -z "$2" ]; then
  python3 "$here/lo_cascade_python.py" "$here/data/P_python.csv" 20000
  for id in H1 H2 P1 P2 P3 P4 S1 S2 S3; do
    # make_H2.py exits 1 by design (disagreement recorded, no figure)
    [ -f "$here/make_$id.py" ] && ( cd "$here" && python3 "make_$id.py" ) || true
  done
fi
