# Critical Findings from Old Code Review

## User's Current Problem
After disabling TimeStepper and Luke:
- **Energy NOT being lost** - shows `Final KinE (preserved): 1 eV`
- **Many steps** - IntraValleyScattering called repeatedly but energy stays at 1 eV
- **Phonon efficiency shows 0%** instead of 75%

## Key Differences: Old vs New Code

### 1. **CRITICAL: Process Base Class**

**Old (Working):**
```cpp
G4CMPPolaronScattering::G4CMPPolaronScattering(const G4String& processName)
  : G4VDiscreteProcess(processName, fUserDefined)  // ← Simple base
```

**New (Broken):**
```cpp
G4CMPIntraValleyScattering::G4CMPIntraValleyScattering(const G4String& processName)
  : G4CMPVProcess(processName, static_cast<G4CMPProcessSubType>(331))  // ← Complex base
```

**Issue**: G4CMPVProcess is designed for drift processes with complex kinematics. For discrete scattering, G4VDiscreteProcess is simpler and more reliable.

---

### 2. **Energy Loss Mechanism (Both Correct)**

Both old and new call:
```cpp
aParticleChange->ProposeLocalEnergyDeposit(E_loss);
```

This is correct - energy loss should work with both approaches **IF** PostStepDoIt executes.

---

### 3. **The nIL (Interaction Length) Check Problem**

**Old code (Lines 121-141) has BUGGY redundant checks:**
```cpp
if (nIL > 0.) {
    G4cout << "  → Skipping (nIL > 0)" << G4endl;
    // ... return early
}
// ...
if (GetNumberOfInteractionLengthLeft() > 0.) {
    // ... return early again  ← DUPLICATE CHECK!
}
```

**Our new code removed this:**
```cpp
if (!fRateModel->IsPolaronTrack(aTrack)) {
    if (GetVerboseLevel() > 2) {
      G4cout << "[IntraValley Step " << step_count << "] SKIP: Not a polaron" << G4endl;
    }
    return aParticleChange;  // ← CORRECT: Only skip non-polarons
}
```

So our fix was actually **correct**.

---

### 4. **The Real Problem: You Disabled TimeStepper**

```
You wrote: "I deactivate the those ... AddG4CMPProcess(tmStep, particle)"
```

**This breaks the simulation.** TimeStepper is NOT optional - it:
- Controls step size in electric field
- Prevents carriers from over-accelerating
- Without it, Geant4 doesn't know when to limit steps

**Result**: Without TimeStepper:
- Steps may be too long
- PostStepDoIt might not execute at right times
- Energy loss code never runs

---

## The Phonon Efficiency Bug (New Discovery)

**Output shows:**
```
=== PHONON EMISSION ===
  Formation energy: 0.75 eV
  Phonon efficiency: 0%          ← WRONG! Should be 75%
  Effective energy: 0 eV
  Number of LO phonons: 0
```

This is printed from `G4CMPPolaronFormation::EmitPolaronPhonons()`.

**Likely cause:** The ConfigManager's `GetPolaronPhononEfficiency()` is returning 0 instead of 0.75.

Check in your G4CMPConfigManager initialization - the efficiency might be hardcoded to 0 or not set by your macro.

---

## Immediate Fixes Required

### Fix 1: Re-enable TimeStepper (CRITICAL)
```cpp
// In G4CMPPhysics.cc
particle = edrift;
AddG4CMPProcess(tmStep, particle);      // ← RE-ENABLE THIS
// AddG4CMPProcess(luke, particle);      
AddG4CMPProcess(polaron, particle);     
AddG4CMPProcess(intraValley, particle); 
```

### Fix 2: Fix Phonon Efficiency
Add to your test macro:
```
/g4cmp/config/polaronPhononEfficiency 0.75
```

Or check that `G4CMPConfigManager.cc` initializes it correctly:
```cpp
polaronPhononEfficiency(getenv("G4CMP_POLARON_EFFICIENCY")?
  strtod(getenv("G4CMP_POLARON_EFFICIENCY"),0):0.75),
```

### Fix 3: Check IntraValley Rate Model

The old code uses `G4CMPPolaronScatteringRate` which explicitly calls:
```cpp
if (mechanism == 0) {  // Acoustic
    E_loss = 0.001 * eV;
} else if (mechanism == 1) {  // Optical
    E_loss = 0.0597 * eV;
}
```

Our new code also does this - should be fine.

---

## Test Sequence (When Ready)

1. Re-enable TimeStepper
2. Set phonon efficiency to 0.75
3. Recompile with `cd library && make clean && make install`
4. Run test macro
5. Check output:
   - Should see "Phonon efficiency: 75%" ✓
   - Should see Energy dropping ~60 meV per optical scatter ✓
   - Should see track terminating after ~17 scatters ✓

---

## Old Code Files Uploaded (Reference)
- `G4CMPPolaronScattering.cc` - Working scattering process
- `G4CMPPolaronScatteringRate.cc` - Rate calculation with Mathiessen's rule
- `G4CMPBareToPolaron.cc` - Particle conversion (not used in current design)
- `G4CMPTimeStepper.cc` - Step size controller (NEEDED)

**Next step**: You review these findings, then we fix the issues above when you return.
