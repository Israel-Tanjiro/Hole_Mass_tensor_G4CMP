# Compilation Fixes

## Issues Found & Fixed

### 1. SetVerboseLevel Redefinition Error
**Problem:** Methods defined as inline in `.hh` files were being redefined in `.cc` files.

**Files affected:**
- G4CMPAcousticScatteringRate.cc
- G4CMPOpticalScatteringRate.cc
- G4CMPImpurityScatteringRate.cc

**Fix:** Remove the full `SetVerboseLevel()` implementation from `.cc` files. The inline version in the header is sufficient.

**Changed in fixed files:** Deleted the entire `SetVerboseLevel()` function body from `.cc` files.

---

### 2. Missing Include: Randomize.hh
**Problem:** `G4UniformRand()` not declared in G4CMPPolaronScatteringRate.cc

**Fix:** Add `#include "Randomize.hh"` at the top of:
- G4CMPPolaronScatteringRate.cc (FIXED_version)

**Already correct in:**
- G4CMPPolaronScatteringKinematics.cc (had it)

---

### 3. Missing Include: G4SystemOfUnits.hh or namespace prefix
**Problem:** `meV` unit not recognized in optical and impurity rate .cc files

**Fix:** Files were missing `#include "G4SystemOfUnits.hh"` 

**Added to all fixed files:**
```cpp
#include "G4SystemOfUnits.hh"
```

**All four fixed rate class files now have this.**

---

### 4. Unused Parameter Warning
**Problem:** `Threshold(G4double Eabove)` doesn't use the `Eabove` parameter

**Files affected:**
- G4CMPOpticalScatteringRate.cc, line 183

**Fix:** Changed parameter name to just underscore to indicate intentional non-use:
```cpp
G4double G4CMPOpticalScatteringRate::Threshold(G4double) const {
  // ...
}
```

---

### 5. Variable Shadowing: pi
**Problem:** Defining local `const G4double pi = 3.14159265359` shadows `CLHEP::pi`

**Files affected:**
- G4CMPPolaronScatteringRate.cc

**Fix:** Use CLHEP namespace pi directly. Changed:
```cpp
// OLD (shadows CLHEP::pi):
const G4double pi = 3.14159265359;
G4double phi = 2.0 * pi * G4UniformRand();

// NEW (uses CLHEP::pi via namespace):
G4double phi = 2.0 * pi * G4UniformRand();
```

The `pi` constant is already in CLHEP/Units/SystemOfUnits.h, so no need to redefine it.

---

## Files to Replace

Replace your current files with these FIXED versions:

```bash
# In your G4CMP/library/src/ directory:

cp FIXES_G4CMPAcousticScatteringRate.cc     G4CMPAcousticScatteringRate.cc
cp FIXES_G4CMPOpticalScatteringRate.cc      G4CMPOpticalScatteringRate.cc
cp FIXES_G4CMPImpurityScatteringRate.cc     G4CMPImpurityScatteringRate.cc
cp FIXES_G4CMPPolaronScatteringRate.cc      G4CMPPolaronScatteringRate.cc
```

---

## Clean Rebuild

After replacing the files:

```bash
cd G4CMP/build
rm -rf CMakeFiles/* CMakeCache.txt
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j4
```

Expected result: **All 10 source files compile without errors or warnings**

---

## Summary of Changes

| File | Issue | Fix |
|------|-------|-----|
| Acoustic.cc | SetVerboseLevel redefined | Removed function body |
| Optical.cc | SetVerboseLevel redefined + unused param + missing units | Removed func + param name + added includes |
| Impurity.cc | SetVerboseLevel redefined | Removed function body |
| PolaronScatteringRate.cc | Missing Randomize.hh + pi shadowing | Added include + use CLHEP::pi |

All other files (header files, kinematics, process class) are correct as-is.
