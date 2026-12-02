# Polaron Downconversion Cascade Integration Guide
## Step-by-Step Implementation for G4CMP

---

## OVERVIEW

This guide provides a step-by-step procedure to integrate the polaron downconversion cascade system into G4CMP. The cascade consists of three physics processes:

1. **G4CMPLOPhononEmission** — Bare carriers emit LO phonons (energy loss cascade)
2. **G4CMPBareToPolaron** — At 48 meV threshold, bare carriers convert to polarons
3. **G4CMPPolaronBoundaryProcess** — Polarons are absorbed at detector boundaries

Supporting infrastructure modifications are required in core G4CMP classes to recognize and handle polaron particles correctly.

---

## PHASE 1: VERIFY PREREQUISITE INFRASTRUCTURE
### ✓ Status: ALREADY COMPLETE in your files

These foundational modifications are already present and working:

### 1.1 **G4CMPUtils.hh** — Polaron Type Predicates
**Location:** `library/include/G4CMPUtils.hh` (lines 56-89)

**What's there:**
```cpp
// Polaron type-checking functions (all overloads for pointer, reference, ParticleDefinition)
G4bool IsElectronPolaron(const G4Track* track);
G4bool IsHolePolaron(const G4Track* track);
G4bool IsPolaron(const G4Track* track);
G4bool IsElectronPolaron(const G4ParticleDefinition* pd);
G4bool IsHolePolaron(const G4ParticleDefinition* pd);
G4bool IsPolaron(const G4ParticleDefinition* pd);
```

**Purpose:** Provides consistent, reusable interface for identifying polaron particles throughout the simulation. Critical for process applicability checks and special-case handling.

---

## PHASE 2: PARTICLE DEFINITIONS & STACKING ACTION
### ✓ Status: ALREADY COMPLETE in your files

### 2.1 **G4CMPDriftElectronPolaron & G4CMPDriftHolePolaron**
**Status:** Defined (particle definitions already exist in G4CMP)

These polaron particles must be defined before they're used. Verify they exist in:
- `library/include/G4CMPDriftElectronPolaron.hh`
- `library/include/G4CMPDriftHolePolaron.hh`

### 2.2 **G4CMPStackingAction.cc** — Polaron Mass Assignment
**Location:** `library/src/G4CMPStackingAction.cc`

**What's been added:**

#### A. Polaron Helper Functions (lines 60-77)
```cpp
inline G4bool IsPolaronChargeCarrier(const G4Track* track) {
  return (G4CMP::IsElectronPolaron(track) || G4CMP::IsHolePolaron(track));
}
```
**Purpose:** Identifies polarons for special case handling (no valley assignment).

#### B. Polaron Detection at Creation (lines 96-150)
```cpp
if (G4CMP::IsElectronPolaron(aTrack) || G4CMP::IsHolePolaron(aTrack)) {
  // DEBUG OUTPUT to polaron_creation.txt
  // Kill secondary polarons trying to leave initial volume
  // Allow primary polarons to continue
}
```
**Purpose:** Debugging and boundary control for polaron propagation.

#### C. ClassifyNewTrack Modifications (lines 173-186)
```cpp
if (IsChargeCarrier()) {
  if (G4CMP::IsElectron(aTrack)) {
    AssignNearestValley(aTrack);
    SetChargeCarrierMass(aTrack);
  } else if (IsIsotropicChargeCarrier(aTrack)) {
    SetHoleMass(aTrack);
  } else if (IsPolaronChargeCarrier(aTrack)) {
    // ← NEW: Polaron mass assignment WITHOUT valley assignment
    SetPolaronMass(aTrack);
  }
}
```
**Purpose:** Route polarons to their own mass initialization path, preventing valley assignment (polarons are isotropic).

#### D. SetPolaronMass() Method (lines 288-318)
```cpp
void G4CMPStackingAction::SetPolaronMass(const G4Track* aTrack) const {
  G4double mass;
  if (G4CMP::IsElectronPolaron(aTrack)) {
    mass = 1.3 * electron_mass_c2 / c_squared;  // Electron polaron
  } else {
    mass = 3.6 * electron_mass_c2 / c_squared;  // Hole polaron
  }
  G4DynamicParticle* dynp = const_cast<G4DynamicParticle*>(aTrack->GetDynamicParticle());
  dynp->SetMass(mass * c_squared);
}
```
**Purpose:** Sets correct effective masses for polaron quasiparticles at creation.

---

## PHASE 3: DRIFT PROCESS MODIFICATIONS
### ✓ Status: ALREADY COMPLETE in your files

### 3.1 **G4CMPVDriftProcess.cc / .hh** — Polaron-Aware Drift
**Location:** `library/src/G4CMPVDriftProcess.cc`

#### A. IsApplicable() Extension (lines 62-66)
```cpp
G4bool G4CMPVDriftProcess::IsApplicable(const G4ParticleDefinition& aPD) {
  return (G4CMP::IsChargeCarrier(aPD) ||
          G4CMP::IsElectronPolaron(aPD) ||  // ← NEW: Accept polarons
          G4CMP::IsHolePolaron(aPD));       // ← NEW: Accept polarons
}
```
**Purpose:** Allows drift processes to act on polarons, not just bare carriers.

#### B. PostStepGetPhysicalInteractionLength() Minimum Step (lines 72-100)
```cpp
if (G4CMP::IsElectronPolaron(&track) || G4CMP::IsHolePolaron(&track)) {
  minLength = 0.1 * mm;  // Polaron minimum step length
}
return minLength < trueLength ? trueLength : minLength;
```
**Purpose:** Prevents polarons from getting stuck with zero step lengths.

#### C. FillParticleChange() — Polaron Mass Preservation (lines 107-158)
```cpp
// First overload (momentum-based)
else if (G4CMP::IsElectronPolaron(GetCurrentTrack()) ||
         G4CMP::IsHolePolaron(GetCurrentTrack())) {
  energy = GetCurrentTrack()->GetKineticEnergy();
  FillParticleChange(ivalley, energy, p);
}

// Second overload (energy-based)
else if (G4CMP::IsElectronPolaron(GetCurrentTrack()) ||
         G4CMP::IsHolePolaron(GetCurrentTrack())) {
  // POLARON CASE - use fixed polaron mass from stacking action
  G4double mass = GetCurrentTrack()->GetDynamicParticle()->GetMass();
  aParticleChange.ProposeMass(mass);  // Preserve existing mass
}
```
**Purpose:** Prevents mass recalculation for polarons (they don't have valleys or band structure).

---

## PHASE 4: BOUNDARY PROCESS MODIFICATIONS
### Status: CHECK YOUR FILES

These modifications may need to be added to:
- `library/src/G4CMPDriftBoundaryProcess.cc`
- `library/src/G4CMPBoundaryUtils.cc`
- `library/include/G4CMPBoundaryUtils.hh`

**Key modifications needed:**
1. Add polaron absorption thresholds (`minKEPolaron`, `minKHPolaron`)
2. Add polaron-specific reflection method
3. Update `AbsorbTrack()`, `DoAbsorption()`, `DoReflection()` to route polarons separately
4. Add polaron material property table lookups

**Verification:** Check for these patterns:
```cpp
if (G4CMP::IsElectronPolaron(&track) || G4CMP::IsHolePolaron(&track)) {
  // Polaron-specific boundary logic
}
```

---

## PHASE 5: SURFACE PROPERTY & MATERIAL PROPERTIES
### Status: CHECK YOUR FILES

These files may need polaron-specific additions:
- `library/src/G4CMPSurfaceProperty.cc`
- `library/include/G4CMPSurfaceProperty.hh`

**Key additions needed:**
1. `FillPolaronMaterialPropertiesTable()` method
2. `GetPolaronMaterialPropertiesTablePointer()` accessor
3. Polaron electrode definitions
4. Worker thread copies for parallel execution

---

## PHASE 6: PHYSICS LIST INTEGRATION ✓ COMPLETE

### 6.1 **G4CMPPhysics.cc** — Process Registration
**Location:** `library/src/G4CMPPhysics.cc`

#### A. Headers Added (lines 74-79)
```cpp
#include "G4CMPDriftElectronPolaron.hh"
#include "G4CMPDriftHolePolaron.hh"
#include "G4CMPLOPhononEmission.hh"      // ← NEW
#include "G4CMPBareToPolaron.hh"         // ← NEW
#include "G4CMPPolaronBoundaryProcess.hh" // ← NEW
```

#### B. ConstructParticle() — Polaron Definition (lines 96-97)
```cpp
G4CMPDriftElectronPolaron::Definition();
G4CMPDriftHolePolaron::Definition();
```

#### C. Process Creation (lines 156-161)
```cpp
const G4CMPProcessSubType fBareToPolaron = static_cast<G4CMPProcessSubType>(322);
const G4CMPProcessSubType fLOPhononEmission = static_cast<G4CMPProcessSubType>(323);
G4VProcess* loEmission = new G4CMPLOPhononEmission();
G4VProcess* bareToPolaron = new G4CMPBareToPolaron();
G4VProcess* polaronBoundary = new G4CMPPolaronBoundaryProcess();
```

#### D. Process Registration to Bare Carriers (lines 198-208)
```cpp
particle = edrift;  // Electrons
AddG4CMPProcess(loEmission, particle);      // LO emission (high energy)
AddG4CMPProcess(bareToPolaron, particle);   // Polaron formation (low energy)

particle = hdrift;  // Holes
AddG4CMPProcess(loEmission, particle);      // LO emission (high energy)
AddG4CMPProcess(bareToPolaron, particle);   // Polaron formation (low energy)
```
**Order matters:** LO emission BEFORE polaron formation (energy cascade).

#### E. Process Registration to Polarons (lines 226-237)
```cpp
G4ParticleDefinition* epDrift = G4CMPDriftElectronPolaron::Definition();
AddG4CMPProcess(tmStep, epDrift);           // Time stepper
AddG4CMPProcess(polaronBoundary, epDrift);  // Boundary absorption
AddG4CMPProcess(eLimit, epDrift);           // Energy limiter

G4ParticleDefinition* hpDrift = G4CMPDriftHolePolaron::Definition();
AddG4CMPProcess(tmStep, hpDrift);
AddG4CMPProcess(polaronBoundary, hpDrift);
AddG4CMPProcess(eLimit, hpDrift);
```
**Critical:** Polarons get boundary process to be absorbed, NOT drift processes.

---

## BUILD & TEST CHECKLIST

### Step 1: Clean Build
```bash
cd /path/to/G4CMP/build
make clean
cmake ..
make -j4
```

### Step 2: Verify Headers
Check that G4CMP can find:
- `G4CMPLOPhononEmission.hh`
- `G4CMPBareToPolaron.hh`
- `G4CMPPolaronBoundaryProcess.hh`
- `G4CMPDriftElectronPolaron.hh`
- `G4CMPDriftHolePolaron.hh`

### Step 3: Rebuild Application
```bash
cd /path/to/g4cmpCharge/build
rm -f g4cmpCharge
cmake ..
make -j4
```

### Step 4: Test Execution
```bash
./g4cmpCharge macro/run/initialize.mac
```

### Step 5: Verify Output Files
Look for:
- `LOPhononCascade.txt` — Shows cascade steps with energy loss
- `polaron_creation.txt` — Records polaron formation events
- `polaron_killed.txt` — Records boundary-crossing kills

---

## CRITICAL ISSUES & SOLUTIONS

### Issue 1: "IsApplicable not overridden for polaron"
**Cause:** Process doesn't check for polaron particles
**Solution:** Add to all drift processes:
```cpp
G4bool YourProcess::IsApplicable(const G4ParticleDefinition& aPD) {
  return (G4CMP::IsChargeCarrier(aPD) ||
          G4CMP::IsElectronPolaron(aPD) ||
          G4CMP::IsHolePolaron(aPD));
}
```

### Issue 2: "Polarons stuck at boundary"
**Cause:** No boundary process registered for polarons
**Solution:** Add to G4CMPPhysics::ConstructProcess():
```cpp
AddG4CMPProcess(polaronBoundary, epDrift);
AddG4CMPProcess(polaronBoundary, hpDrift);
```

### Issue 3: "Polaron has wrong mass"
**Cause:** SetPolaronMass() not called in StackingAction
**Solution:** Verify ClassifyNewTrack has:
```cpp
else if (IsPolaronChargeCarrier(aTrack)) {
  SetPolaronMass(aTrack);
}
```

### Issue 4: "LO emission not triggering"
**Cause:** Process not registered to physics list
**Solution:** Add to G4CMPPhysics::ConstructProcess():
```cpp
AddG4CMPProcess(loEmission, edrift);
AddG4CMPProcess(loEmission, hdrift);
```

### Issue 5: "Particles don't convert to polarons"
**Cause:** BareToPolaron not registered
**Solution:** Add to G4CMPPhysics::ConstructProcess():
```cpp
AddG4CMPProcess(bareToPolaron, edrift);
AddG4CMPProcess(bareToPolaron, hdrift);
```

---

## FILE SUMMARY TABLE

| File | Type | Status | Key Lines | Purpose |
|------|------|--------|-----------|---------|
| G4CMPUtils.hh | Header | ✓ Complete | 56-89 | Polaron type predicates |
| G4CMPStackingAction.cc | Source | ✓ Complete | 60-318 | Polaron mass assignment, valley rejection |
| G4CMPVDriftProcess.cc | Source | ✓ Complete | 62-158 | IsApplicable, mass preservation |
| G4CMPPhysics.cc | Source | ✓ Complete | 74-237 | Process registration |
| G4CMPDriftBoundaryProcess.cc | Source | ⚠ Check | TBD | Polaron absorption at boundaries |
| G4CMPBoundaryUtils.cc/.hh | Source/Header | ⚠ Check | TBD | Polaron material properties |
| G4CMPSurfaceProperty.cc/.hh | Source/Header | ⚠ Check | TBD | Polaron surface tables |

---

## INTEGRATION ORDER (RECOMMENDED)

1. ✅ Verify G4CMPUtils.hh polaron predicates exist
2. ✅ Verify G4CMPStackingAction modifications are in place
3. ✅ Verify G4CMPVDriftProcess modifications are in place
4. ✅ Verify G4CMPPhysics.cc process registration
5. ⚠️ Check G4CMPDriftBoundaryProcess for polaron support
6. ⚠️ Check G4CMPBoundaryUtils for polaron properties
7. ⚠️ Check G4CMPSurfaceProperty for polaron tables
8. 🔧 Clean rebuild of G4CMP library
9. 🔧 Clean rebuild of application
10. ✅ Test with LO cascade macro

---

## SUCCESS INDICATORS

When integration is complete and working:

✓ Application compiles without errors  
✓ `LOPhononCascade.txt` shows cascading energy loss (~48 meV per step)  
✓ `polaron_creation.txt` shows conversion events at ~48 meV threshold  
✓ No "POLARON KILLED" messages at boundaries (or only secondary ones)  
✓ Energy conservation verified (input ≈ emitted + final)  
✓ Tracks continue past polaron formation (don't freeze)  

---

## NEXT STEPS

1. **Verify boundary process support** — Check DriftBoundaryProcess and BoundaryUtils for polaron cases
2. **Run test cascade** — Execute initialization macro and inspect output files
3. **Debug any issues** — Use verbose output to trace cascade progression
4. **Optimize polaron masses** — Adjust 1.3 m_e and 3.6 m_e to match your material if needed
5. **Extend to full detector** — Once cascade validates, integrate into complete detector simulation

---

**Document Version:** 1.0  
**Date:** May 27, 2026  
**Status:** Ready for Integration  
