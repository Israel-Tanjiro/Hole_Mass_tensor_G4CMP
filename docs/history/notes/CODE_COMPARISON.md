# Code Comparison: What Changed in PostStepDoIt

## Critical Section: Initialization

### BEFORE (❌ Wrong - Energy Not Applied)
```cpp
G4VParticleChange* G4CMPIntraValleyScattering::PostStepDoIt(const G4Track& aTrack,
                                                             const G4Step& aStep) {
  // ... setup ...
  
  // ❌ PROBLEM: Creating local variable, not using inherited member
  G4ParticleChangeForLoss* aParticleChange = new G4ParticleChangeForLoss();
  aParticleChange->InitializeForPostStep(aTrack);
```

### AFTER (✓ Correct - Energy Applied)
```cpp
G4VParticleChange* G4CMPIntraValleyScattering::PostStepDoIt(const G4Track& aTrack,
                                                             const G4Step& aStep) {
  // ... setup ...
  
  // ✓ CORRECT: Initialize inherited member variable from G4CMPVDriftProcess
  InitializeParticleChange(GetValleyIndex(aTrack), aTrack);
```

---

## Critical Section: Early Returns

### BEFORE
```cpp
if (!isPolaron) {
  G4cout << "║ → SKIP: Not a polaron, returning empty change" << G4endl;
  return aParticleChange;  // ❌ Returns copy, not reference
}

if (E_initial <= 0.) {
  aParticleChange->ProposeTrackStatus(fStopAndKill);  // ❌ Pointer dereference
  ClearNumberOfInteractionLengthLeft();
  return aParticleChange;
}
```

### AFTER
```cpp
if (!isPolaron) {
  G4cout << "║ → SKIP: Not a polaron, returning" << G4endl;
  return &aParticleChange;  // ✓ Returns reference to member
}

if (E_initial <= 0.) {
  aParticleChange.ProposeTrackStatus(fStopAndKill);  // ✓ Member access
  ClearNumberOfInteractionLengthLeft();
  return &aParticleChange;
}
```

---

## Critical Section: Insufficient Energy

### BEFORE
```cpp
if (E_initial <= E_loss) {
  G4cout << "║ STATUS: ✗ KILLED (insufficient energy)" << G4endl;
  
  aParticleChange->ProposeTrackStatus(fStopAndKill);  // ❌ Pointer
  aParticleChange->ProposeLocalEnergyDeposit(E_initial);
  
  ClearNumberOfInteractionLengthLeft();
  return aParticleChange;
}
```

### AFTER
```cpp
if (E_initial <= E_loss) {
  G4cout << "║ STATUS: ✗ KILLED (insufficient energy)" << G4endl;
  
  aParticleChange.ProposeTrackStatus(fStopAndKill);  // ✓ Member
  aParticleChange.ProposeLocalEnergyDeposit(E_initial);
  
  ClearNumberOfInteractionLengthLeft();
  return &aParticleChange;
}
```

---

## Critical Section: Apply Energy Loss

### BEFORE (❌ Energy Never Applied)
```cpp
// ❌ WRONG: FillParticleChange() called on local variable
// This doesn't update the inherited aParticleChange that Geant4 uses!
FillParticleChange(GetValleyIndex(aTrack), E_final, new_dir);
aParticleChange->ProposeTrackStatus(fAlive);  // ❌ Pointer

// ... debug output ...

return aParticleChange;  // Returns copy!
```

### AFTER (✓ Energy Applied)
```cpp
// ✓ CORRECT: FillParticleChange() updates inherited member variable
// Geant4 tracking system will use this to update the track!
FillParticleChange(GetValleyIndex(aTrack), E_final, new_dir);

if (E_final > 0.) {
  aParticleChange.ProposeTrackStatus(fAlive);  // ✓ Member
} else {
  aParticleChange.ProposeLocalEnergyDeposit(E_initial);
  aParticleChange.ProposeTrackStatus(fStopAndKill);
}

// ... debug output ...

return &aParticleChange;  // ✓ Returns reference to member
```

---

## Summary: Key Differences

| Aspect | Before | After |
|--------|--------|-------|
| **Variable Creation** | Local: `new G4ParticleChangeForLoss()` | None — use inherited member |
| **Initialization** | `->InitializeForPostStep()` | `InitializeParticleChange(valley, track)` |
| **Access** | Pointer: `aParticleChange->XXX()` | Member: `aParticleChange.XXX()` |
| **FillParticleChange()** | Affects local variable (ignored!) | Affects inherited member (used by Geant4!) |
| **Return** | `return aParticleChange;` | `return &aParticleChange;` |
| **Energy Updated?** | ❌ NO — local variable is discarded | ✓ YES — member variable used by Geant4 |

---

## Why It Matters

### The Problem Chain
1. Old code created **local** `G4ParticleChangeForLoss*`
2. Called `FillParticleChange()` on it
3. Returned the local variable
4. But Geant4 was waiting for updates to the **inherited member** `aParticleChange`
5. Result: Energy loss calculated but never applied!

### The Solution Chain
1. Use inherited **member variable** `aParticleChange` from `G4VDiscreteProcess`
2. Initialize it with `InitializeParticleChange()`
3. Update it with `FillParticleChange()`
4. Return reference to it: `&aParticleChange`
5. Result: Geant4 tracking system applies the energy loss! ✓

---

## Reference: How Luke Scattering Does It

```cpp
G4VParticleChange* G4CMPLukeScattering::PostStepDoIt(const G4Track& aTrack,
                                                     const G4Step& aStep) {
  InitializeParticleChange(GetValleyIndex(aTrack), aTrack);  // Initialize member
  // ... do physics ...
  FillParticleChange(newValley, Erecoil, v_loc);  // Update member
  // ... handle track status ...
  return &aParticleChange;  // Return reference to member
}
```

**This is the exact pattern we now follow in IntraValley scattering.** ✓

