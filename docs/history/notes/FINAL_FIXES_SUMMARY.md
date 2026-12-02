# Final Compilation Fixes - eV Units & Member Order

## All Issues Fixed ✓

### 1. Work in eV instead of meV
**Changed in G4CMPPolaronScatteringRate.cc:**
- Acoustic energy loss: `1.0 * meV` → `0.001 * eV`
- Optical energy loss: `59.7 * meV` → `0.0597 * eV`
- Output format: `E_loss / meV << " meV"` → `E_loss / eV << " eV"`

**Files updated:**
- ✅ G4CMPPolaronScatteringRate.cc (UPDATED)

---

### 2. Add missing static members to Acoustic header
**Added to G4CMPAcousticScatteringRate.hh:**
```cpp
static const G4double fE1_Deform_Electron_Sapphire;
static const G4double fE1_Deform_Hole_Sapphire;
static const G4double fDensity_Sapphire;
static const G4double fSoundVelocity_Sapphire;
```

**Files updated:**
- ✅ G4CMPAcousticScatteringRate.hh (RECREATED)
- ✅ G4CMPAcousticScatteringRate.cc (RECREATED)

---

### 3. Fix member initialization order
**Changed in G4CMPPolaronScatteringRate.cc:**
```cpp
// OLD (wrong order):
: G4CMPVScatteringRate(aName),
  fVerboseLevel(0),
  fAcousticRate(0),
  fOpticalRate(0),
  fImpurityRate(0) {

// NEW (correct order - matches declaration order):
: G4CMPVScatteringRate(aName),
  fAcousticRate(0),
  fOpticalRate(0),
  fImpurityRate(0),
  fVerboseLevel(0) {
```

**Files updated:**
- ✅ G4CMPPolaronScatteringRate.cc (UPDATED)

---

### 4. Fix Threshold parameter
**Changed in headers:**
```cpp
// OLD:
virtual G4double Threshold(G4double Eabove) const;

// NEW (parameter unused):
virtual G4double Threshold(G4double) const;
```

**Files updated:**
- ✅ G4CMPOpticalScatteringRate.hh (RECREATED)
- ✅ G4CMPImpurityScatteringRate.hh (RECREATED)

---

## Files Ready to Use

All corrected files are in: `/Users/quantum/Documents/Claude/Projects/Polaron Downconversion/`

**Copy these to your G4CMP/library/:**

```bash
# Headers
cp G4CMPAcousticScatteringRate.hh        /path/to/G4CMP/library/include/
cp G4CMPOpticalScatteringRate.hh         /path/to/G4CMP/library/include/
cp G4CMPImpurityScatteringRate.hh        /path/to/G4CMP/library/include/
cp G4CMPPolaronScatteringRate.hh         /path/to/G4CMP/library/include/
cp G4CMPPolaronScattering.hh             /path/to/G4CMP/library/include/
cp G4CMPPolaronScatteringKinematics.hh   /path/to/G4CMP/library/include/

# Implementation
cp G4CMPAcousticScatteringRate.cc        /path/to/G4CMP/library/src/
cp G4CMPOpticalScatteringRate.cc         /path/to/G4CMP/library/src/
cp G4CMPImpurityScatteringRate.cc        /path/to/G4CMP/library/src/
cp G4CMPPolaronScatteringRate.cc         /path/to/G4CMP/library/src/
cp G4CMPPolaronScattering.cc             /path/to/G4CMP/library/src/
cp G4CMPPolaronScatteringKinematics.cc   /path/to/G4CMP/library/src/
```

---

## Clean Rebuild

```bash
cd /path/to/G4CMP/build
rm -rf CMakeFiles/* CMakeCache.txt
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j4
```

**Expected: Compiles without errors or warnings ✓**

---

## Unit Consistency

All energy values now in eV:
- Acoustic loss: 0.001 eV (was 1 meV)
- Optical loss: 0.0597 eV (was 59.7 meV)
- Screening energies: eV
- Deformation potentials: eV

All rates work consistently in SI base units (J, Hz, etc.) with eV as the human-readable unit for energy values.
