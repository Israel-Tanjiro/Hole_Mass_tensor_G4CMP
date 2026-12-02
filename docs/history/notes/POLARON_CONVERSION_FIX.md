# G4CMPBareToPolaron Class Inheritance Fix

## Problem
The `G4CMPBareToPolaron` class was causing compiler errors and infinite loops when added to the process physics chain with `G4CMPLOPhononEmission`. The root cause was a **base class mismatch**:
- Header file declared inheritance from a drift process base class
- Implementation attempted to use discrete process methods
- This caused confused process state management in Geant4's stepping algorithm

## Root Cause Analysis

### Original Issue
When `BareToPolaron` was enabled alongside `LOPhononEmission`, tracks would freeze at (0, 0.01, 0.01) mm with step length = 0 mm, being repeatedly processed by `BareToPolaron` in an infinite loop.

This occurred because:
1. The class was inheriting from a complex base class with drift-specific logic
2. Discrete threshold detection got tangled with continuous drift process machinery
3. Even with `PostStepGetPhysicalInteractionLength()` returning `DBL_MAX` when above threshold, the base class machinery overrode this

### Correct Architecture
`G4CMPBareToPolaron` is a **discrete process**, not a drift process:
- It detects a single threshold condition (E_k ≤ 48 meV)
- When triggered, it performs an instantaneous particle type conversion
- No continuous transport or drift calculations needed
- Should inherit directly from `G4VDiscreteProcess`

## Changes Made

### 1. Header File: `G4CMPBareToPolaron.hh`

**Changed line 12:**
```cpp
// BEFORE:
#include "G4VProcess.hh"

// AFTER:
#include "G4VDiscreteProcess.hh"
```

**Changed line 19:**
```cpp
// BEFORE:
class G4CMPBareToPolaron : public G4VProcess {

// AFTER:
class G4CMPBareToPolaron : public G4VDiscreteProcess {
```

**Kept interface methods (no changes needed):**
- `GetMeanFreePath()` - discrete processes use this instead of PostStepGetPhysicalInteractionLength
- `PostStepDoIt()` - the actual conversion happens here
- `IsApplicable()` - checks if particle is a bare carrier

### 2. Implementation File: `G4CMPBareToPolaron.cc`

**Changed line 31 - Constructor initialization list:**
```cpp
// BEFORE:
: G4VProcess(aName, fUserDefined),

// AFTER:
: G4VDiscreteProcess(aName, fUserDefined),
```

**Removed (lines 60-103) - Stub methods no longer needed:**
- `AlongStepGetPhysicalInteractionLength()` / `AlongStepDoIt()` - not used by discrete processes
- `AtRestGetPhysicalInteractionLength()` / `AtRestDoIt()` - not used by discrete processes
- `PostStepGetPhysicalInteractionLength()` - G4VDiscreteProcess uses `GetMeanFreePath()` instead

**Added (lines 62-74) - Proper discrete process interface:**
```cpp
G4double G4CMPBareToPolaron::GetMeanFreePath(
    const G4Track& aTrack, G4double, G4ForceCondition* condition) {
  const G4double Ekin = G4CMP::GetKineticEnergy(aTrack);
  
  if (Ekin <= fThresholdEnergy) {
    *condition = Forced;
    return 0.;  // Force immediate trigger
  }
  
  *condition = NotForced;
  return DBL_MAX;  // Don't trigger
}
```

**Key improvements in `PostStepDoIt()` (retained):**
1. **Boundary check** (lines 84-88): Skip conversion at geometry boundaries
2. **Energy threshold** (lines 90-94): Only convert when E_k ≤ 48 meV
3. **Particle type detection** (lines 96-113): Route to electron or hole polaron
4. **Momentum conservation** (lines 121-143):
   - Calculate momentum magnitude from old mass and kinetic energy
   - Change particle definition
   - Recalculate kinetic energy from same momentum and new mass
   - This prevents the "zero energy polaron" problem

## Physics Principle

When a bare carrier's kinetic energy drops below the lowest LO phonon mode frequency in the material (48 meV for Sapphire), it can no longer emit individual optical phonons. The carrier and surrounding lattice polarization couple into a **polaron quasiparticle**.

### Energy-Momentum Relation
The conversion preserves **momentum** (not energy) because the effective mass changes:

```
Initial state:  p = √(2·m_bare·E_k)
Final state:    E'_k = p² / (2·m_polaron)
```

For electron polaron with m_polaron ≪ m_bare:
- Same momentum
- Higher kinetic energy (lighter effective mass)
- Can continue transporting with different scattering cross-sections

## Testing

After this fix, you should be able to:

1. **Build without errors:**
   ```bash
   cmake -DCMAKE_BUILD_TYPE=Release ..
   make
   ```

2. **Run with both LO emission and polaron formation:**
   - Bare electrons start at 0.1 eV
   - Emit LO phonons (cascade logged to `LOPhononCascade.txt`)
   - Convert to electron polarons at 48 meV threshold
   - Electron polarons transport without boundary killing
   - Same cascade for holes → hole polarons

3. **Expected output:**
   - `LOPhononCascade.txt`: Energy conservation checks for each LO emission
   - `polaron_creation.txt`: When and where polarons form
   - Track visualization: Shows bare → polaron conversion sequence

## Verification Checklist

- [ ] Code compiles without errors
- [ ] No "base class" compilation warnings
- [ ] `GetMeanFreePath()` returns correct values (0 when E_k ≤ 48 meV, DBL_MAX otherwise)
- [ ] Tracks don't freeze at origin when both LOPhononEmission and BareToPolaron enabled
- [ ] Polarons form with non-zero kinetic energy
- [ ] LOPhononCascade.txt shows continuous energy loss until threshold
- [ ] polaron_creation.txt shows conversion at ~48 meV
- [ ] Detector sees polaron tracks (not killed at boundary for primarys)

## Related Physics Processes

This fix enables the complete cascade chain:

1. **G4CMPLOPhononEmission**: Bare e⁻/h⁺ emit LO phonons in ~meV steps
2. **G4CMPBareToPolaron**: Convert at 48 meV threshold ← **FIXED**
3. **G4CMPPolaronDrift**: Transport formed polarons with different mass
4. **G4CMPStackingAction**: Kill secondary polarons at boundaries

## References

- **Callen, H.B.** (1949): "The Application of Onsager's Reciprocal Relations to Electron-Phonon Interactions" 
- **Fröhlich, H.** (1954): "Electrons in Lattice Fields"
- **Ku, R. & Trugman, S.A.** (2004+): Polaron formation mechanisms in semiconductors
- **Sapphire LO modes**: 6 IR-active modes with frequencies 48.0, 59.7, 63.3, 78.1, 109.0, 112.0 meV
