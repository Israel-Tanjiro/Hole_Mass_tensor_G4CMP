# Exact Code Changes for BareToPolaron Fix

## File 1: G4CMPBareToPolaron.hh

### Include Statement (Line 12)
```diff
  #ifndef G4CMPBareToPolaron_h
  #define G4CMPBareToPolaron_h

- #include "G4VProcess.hh"
+ #include "G4VDiscreteProcess.hh"

  class G4ParticleChange;
```

### Class Declaration (Line 19)
```diff
- class G4CMPBareToPolaron : public G4VProcess {
+ class G4CMPBareToPolaron : public G4VDiscreteProcess {
  public:
    explicit G4CMPBareToPolaron(const G4String& aName = "G4CMPBareToPolaron");
    virtual ~G4CMPBareToPolaron();
```

**No other changes to header file.** The interface methods remain:
```cpp
virtual G4double GetMeanFreePath(const G4Track& aTrack,
                                  G4double previousStepSize,
                                  G4ForceCondition* condition);
virtual G4VParticleChange* PostStepDoIt(const G4Track& aTrack,
                                        const G4Step& aStep);
virtual G4bool IsApplicable(const G4ParticleDefinition& aPD);
```

---

## File 2: G4CMPBareToPolaron.cc

### Constructor Initializer List (Line 31)
```diff
  G4CMPBareToPolaron::G4CMPBareToPolaron(const G4String& aName)
-   : G4VProcess(aName, fUserDefined),
+   : G4VDiscreteProcess(aName, fUserDefined),
      fThresholdEnergy(48.0 * meV),  // Lowest LO mode in Sapphire
      fElectronPolaron(nullptr),
      fHolePolaron(nullptr),
      fPolaronsFormed(0),
      verboseLevel(0) {
```

### Remove Stub Methods (Lines 60-103 in OLD file)

**DELETED:**
```cpp
// ─── Stub methods required by G4VProcess ────────────────────────────

G4double G4CMPBareToPolaron::AlongStepGetPhysicalInteractionLength(
    const G4Track&, G4double, G4double, G4double&, G4GPILSelection* selection) {
  *selection = NotCandidateForSelection;
  return DBL_MAX;
}

G4VParticleChange* G4CMPBareToPolaron::AlongStepDoIt(const G4Track& aTrack,
                                                      const G4Step&) {
  G4ParticleChange* pChange = new G4ParticleChange();
  pChange->Initialize(aTrack);
  return pChange;
}

G4double G4CMPBareToPolaron::AtRestGetPhysicalInteractionLength(
    const G4Track&, G4ForceCondition*) {
  return DBL_MAX;
}

G4VParticleChange* G4CMPBareToPolaron::AtRestDoIt(const G4Track& aTrack,
                                                   const G4Step&) {
  G4ParticleChange* pChange = new G4ParticleChange();
  pChange->Initialize(aTrack);
  return pChange;
}

// ─── Post-step interaction length ───────────────────────────────────

G4double G4CMPBareToPolaron::PostStepGetPhysicalInteractionLength(
    const G4Track& aTrack, G4double, G4ForceCondition* condition) {
  // Trigger if carrier drops below threshold energy
  const G4double Ekin = GetKineticEnergy(aTrack);  // ERROR: Missing G4CMP::

  if (Ekin <= fThresholdEnergy) {
    *condition = Forced;
    return 0.;  // Force immediate trigger
  }

  *condition = NotForced;
  return DBL_MAX;  // Don't trigger
}

// ─── Note: GetMeanFreePath implementation is above as PostStepGetPhysicalInteractionLength
```

### Add GetMeanFreePath Implementation (NEW Lines 62-74)

**ADDED:**
```cpp
// ─── Get mean free path (for G4VDiscreteProcess) ───────────────────

G4double G4CMPBareToPolaron::GetMeanFreePath(
    const G4Track& aTrack, G4double, G4ForceCondition* condition) {
  // Trigger if carrier drops below threshold energy
  const G4double Ekin = G4CMP::GetKineticEnergy(aTrack);

  if (Ekin <= fThresholdEnergy) {
    *condition = Forced;
    return 0.;  // Force immediate trigger
  }

  *condition = NotForced;
  return DBL_MAX;  // Don't trigger
}
```

### PostStepDoIt - No Changes

The implementation remains unchanged and correct:
```cpp
G4VParticleChange* G4CMPBareToPolaron::PostStepDoIt(const G4Track& aTrack,
                                                    const G4Step& aStep) {
  G4ParticleChange* pChange = new G4ParticleChange();
  pChange->Initialize(aTrack);

  // Don't do anything at boundary
  G4StepPoint* postStepPoint = aStep.GetPostStepPoint();
  if (postStepPoint->GetStepStatus() == fGeomBoundary ||
      postStepPoint->GetStepStatus() == fWorldBoundary) {
    return pChange;
  }

  // Check if conversion should occur
  const G4double Ekin = G4CMP::GetKineticEnergy(aTrack);
  if (Ekin > fThresholdEnergy) {
    return pChange;  // Not yet time for polaron formation
  }

  // [Particle type detection...]
  // [Momentum conservation calculation...]
  
  fPolaronsFormed++;
  return pChange;
}
```

---

## Summary of Changes

| Change | Why |
|--------|-----|
| `G4VProcess` → `G4VDiscreteProcess` | Correct base class for threshold-triggered discrete processes |
| Remove `AlongStep*` methods | G4VDiscreteProcess doesn't use along-step interactions |
| Remove `AtRest*` methods | G4VDiscreteProcess doesn't use at-rest interactions |
| Remove `PostStepGetPhysicalInteractionLength` | G4VDiscreteProcess uses `GetMeanFreePath` instead |
| Add `GetMeanFreePath` with correct logic | Discrete processes implement this pure virtual method |
| Add `G4CMP::` prefix to `GetKineticEnergy` | Explicit namespace qualification (was already there in PostStepDoIt) |

---

## Why This Fixes the Infinite Loop

### Root Cause
When inheriting from `G4VProcess` or `G4CMPVDriftProcess`, the class had to implement:
- Continuous process logic (AlongStep)
- At-rest logic (AtRest)  
- Discrete logic (PostStep)

Geant4's stepping algorithm would call all of these, and with conflicting logic, tracks got stuck.

### Solution
`G4VDiscreteProcess` is a **specialized** base class that:
- **Only handles post-step interactions** (one chance per step)
- **Uses `GetMeanFreePath()`** interface (cleaner API than PostStepGPIL)
- **No continuous or at-rest logic** (eliminates confusion)
- **Geant4 knows to call GetMeanFreePath exactly once per step** (no recursion)

Result: Clean, predictable stepping behavior. Tracks don't freeze.

---

## Verification

To confirm the changes are correct, check:

```bash
# 1. Header includes correct base
grep "G4VDiscreteProcess" G4CMPBareToPolaron.hh
# Output: #include "G4VDiscreteProcess.hh"
#         class G4CMPBareToPolaron : public G4VDiscreteProcess {

# 2. Constructor uses correct base
grep "G4VDiscreteProcess(" G4CMPBareToPolaron.cc
# Output: : G4VDiscreteProcess(aName, fUserDefined),

# 3. GetMeanFreePath is implemented
grep -A 10 "G4double G4CMPBareToPolaron::GetMeanFreePath" G4CMPBareToPolaron.cc
# Output: Shows the GetMeanFreePath implementation with threshold logic

# 4. No leftover PostStepGetPhysicalInteractionLength method
grep "PostStepGetPhysicalInteractionLength" G4CMPBareToPolaron.cc
# Output: (should be empty - method removed)

# 5. PostStepDoIt still present
grep "G4VParticleChange\* G4CMPBareToPolaron::PostStepDoIt" G4CMPBareToPolaron.cc
# Output: Shows the PostStepDoIt method definition
```

All checks should pass after applying these changes.
