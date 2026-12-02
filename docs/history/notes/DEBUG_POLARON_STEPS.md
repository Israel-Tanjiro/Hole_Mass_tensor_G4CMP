# Polaron Step Debugging Guide

## Problem
Seeing 279,930+ steps when should see ~1000 steps. This indicates a hidden process limiting steps.

## Processes Registered for Polarons
From G4CMPPhysics.cc lines 228-241:

1. **G4CMPTimeStepper** (tmStep) - Takes small steps for drift physics
2. **G4CMPPolaronBoundaryProcess** (polaronBoundary) - Boundary interactions
3. **G4CMPPolaronScattering** (polaronScattering) - Your scattering process
4. **G4CMPTrackLimiter** (eLimit) - Track length/energy limits

## Immediate Fix: Disable TimeStepper

Edit `/Users/quantum/Documents/G4CMP_Mass_Hole_Tensor/G4CMP/library/src/G4CMPPhysics.cc`:

**Line 230:** Comment out:
```cpp
// AddG4CMPProcess(tmStep, epDrift);  // DISABLE FOR POLARON TESTING
```

**Line 238:** Comment out:
```cpp
// AddG4CMPProcess(tmStep, hpDrift);  // DISABLE FOR POLARON TESTING
```

Then rebuild:
```bash
cd G4CMP/build && make -j4
```

## Secondary Investigation: TrackLimiter

If step count still too high, check what **G4CMPTrackLimiter** does:

Search for in G4CMP:
```bash
grep -r "class G4CMPTrackLimiter" /path/to/G4CMP/library/include/
grep -r "GetMeanFreePath\|PostStepGetPhysicalInteractionLength" /path/to/G4CMP/library/src/G4CMPTrackLimiter.cc
```

It may have its own step limiting logic.

## Diagnostic Output to Add

In `G4CMPPolaronScattering::PostStepDoIt()` (around line 105), add:

```cpp
// DEBUG: Report which step we're on
static int step_counter = 0;
step_counter++;
if (step_counter % 1000 == 0) {  // Print every 1000 steps
  G4cout << "POLARON STEP " << step_counter 
         << " E=" << aTrack.GetKineticEnergy()/eV << " eV"
         << " pos=" << aTrack.GetPosition()
         << " StepLength=" << aStep.GetStepLength()/mm << " mm" << G4endl;
}
```

## Reference: Roton Implementation

You mentioned solving similar issues with rotons (acoustic phonons). Check:
- `/path/to/G4CMP/library/src/G4CMPPhononScattering.cc`
- What processes are registered for phonons?
- Does it also use TimeStepper?
- How does it avoid excessive steps?

Compare with polaron setup.

## Expected Behavior After Fix

With TimeStepper disabled:
- **Step sizes:** ~20 mm (from scattering mean free path)
- **Total steps for 100 mm track:** ~5 steps
- **Track length after 1000 steps:** ~20 km (!) ← should terminate earlier

The polaron should scatter, lose direction, and escape the geometry quickly.

