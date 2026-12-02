# Critical Fix: Polaron Energy Update Not Persisting

## The Problem

From the simulation output, we observed:

```
Call #2 (before 1st scatter):  E_kin = 1.0 eV  → Will scatter
PostStepDoIt:                   Energy loss: 1000 → 940 meV ✓ (correct)
Call #3 (after 1st scatter):   E_kin = 1.0 eV  ✗ (WRONG - should be 0.94 eV)
```

**The energy loss was calculated correctly but NOT applied to the track.**

---

## Root Cause

In `PostStepDoIt`, we were creating a **local** `G4ParticleChangeForLoss*` variable:

```cpp
// ❌ WRONG - local variable
G4ParticleChangeForLoss* aParticleChange = new G4ParticleChangeForLoss();
aParticleChange->InitializeForPostStep(aTrack);
// ... update it ...
return aParticleChange;
```

But `FillParticleChange()` is designed to work with the **inherited member variable** `aParticleChange` from `G4VDiscreteProcess`, which is how Luke scattering does it.

---

## The Solution

Changed to use the **inherited member variable pattern** (like Luke scattering):

```cpp
// ✅ CORRECT - use inherited member variable
InitializeParticleChange(GetValleyIndex(aTrack), aTrack);  // Initialize member variable

// ... calculate E_final and new_dir ...

// Update energy and momentum using member variable
FillParticleChange(GetValleyIndex(aTrack), E_final, new_dir);

if (E_final > 0.) {
  aParticleChange.ProposeTrackStatus(fAlive);  // Access as member, not pointer
} else {
  aParticleChange.ProposeLocalEnergyDeposit(E_initial);
  aParticleChange.ProposeTrackStatus(fStopAndKill);
}

return &aParticleChange;  // Return reference to member variable
```

### Key Changes

| Old Code | New Code | Reason |
|----------|----------|--------|
| `G4ParticleChangeForLoss* aParticleChange = new ...` | (removed) | Don't create local; use inherited member |
| `aParticleChange->InitializeForPostStep(aTrack)` | `InitializeParticleChange(GetValleyIndex(aTrack), aTrack)` | Use G4CMPVDriftProcess method |
| `aParticleChange->ProposeXXX()` | `aParticleChange.ProposeXXX()` | Member variable access (dot, not arrow) |
| No `FillParticleChange()` | `FillParticleChange(valley, E_final, new_dir)` | Properly update energy AND momentum |
| `return aParticleChange` | `return &aParticleChange` | Return reference to member |

---

## Why This Works

The inheritance chain is:

```
G4VDiscreteProcess (Geant4 base)
    ↓ has member: aParticleChange
    ↓
G4CMPVProcess (G4CMP base)
    ↓
G4CMPVDriftProcess (provides InitializeParticleChange, FillParticleChange)
    ↓
G4CMPIntraValleyScattering (our class)
```

When we call:
1. **`InitializeParticleChange(valley, track)`** — sets up the inherited `aParticleChange` with correct initial state
2. **`FillParticleChange(valley, E_final, new_dir)`** — updates the inherited `aParticleChange` with new energy and momentum

The Geant4 tracking system then uses this member variable to apply changes to the track.

---

## Expected Behavior After Rebuild

The energy should now **persist** across scattering events:

```
Call #2: E_kin = 1.0 eV    (initial)
  → PostStepDoIt: 1000 → 940 meV
Call #3: E_kin = 0.94 eV   ✓ (CORRECT - energy persisted!)
  → PostStepDoIt: 940 → 880 meV
Call #4: E_kin = 0.88 eV   ✓
  → continues...
```

After ~17 scatterings:
- Energy approaches 91.1 meV (LO threshold)
- Optical scattering freezes out
- Polaron becomes trapped in ground state
- Track terminates

---

## Files Modified

**`G4CMPIntraValleyScattering.cc`** — PostStepDoIt method:
- Line 122: Changed to `InitializeParticleChange(GetValleyIndex(aTrack), aTrack)`
- Lines 131-149: Changed all `aParticleChange->` to `aParticleChange.` (member access)
- Line 268: Using `FillParticleChange()` to update energy and momentum
- Lines 271-276: Proper track status handling
- Line 288: Return `&aParticleChange` reference

---

## Next: Rebuild and Test

```bash
cd /path/to/G4CMP/build
cmake ..
make -j$(nproc)
```

Then run simulation and verify:
- ✓ Energy decreases by ~60 meV per optical scatter
- ✓ Energy persists across steps
- ✓ Polaron thermalizes over ~17 scatterings
- ✓ Threshold crossing at 91.1 meV
- ✓ Track termination when energy exhausted

