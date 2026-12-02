# Debug Output Guide for IntraValley Scattering

## What We Added

Comprehensive debug output to **GetMeanFreePath** and **PostStepDoIt** to track:
1. When GetMeanFreePath is called
2. Whether the carrier is marked as a polaron
3. What scattering rate is calculated
4. Mean free path value
5. Whether PostStepDoIt is executed

---

## Expected Debug Output Pattern

### ✓ Case 1: Polaron Correctly Detected (GOOD)

```
█████ [GetMeanFreePath Call #1] █████
  Particle: G4CMPDriftElectron
  E_kin: 1 eV
  Step#: 2
  Is Polaron? YES ✓                    ← POLARON DETECTED!
  → Loading data for track...
  Γ_total: 488000 Hz                   ← Rate is non-zero!
  v_polaron: 10000 m/s
  λ (MFP): 20.5 µm                     ← Mean free path set
  Condition: NotForced
█████ [GetMeanFreePath END - SCATTERING WILL HAPPEN] █████

╔═══════════════════════════════════════════════════════════╗
║     [PostStepDoIt CALLED] Step #1
║ Particle: G4CMPDriftElectron
║ E_kin: 1 eV
║ Is Polaron? YES ✓                    ← PostStepDoIt executes!
║ → PROCESSING SCATTERING
[IntraValley Step 1] E=1 eV (POLARON) → SCATTERING
IntraValleyScattering_Optical:
  E_initial = 1 eV
  ΔE_loss = 0.0597 eV                  ← Energy loss applied!
  ...
  ENERGY LOSS: Optical loses 0.0597 eV : 1 eV -> 0.9403 eV
  TRACK ALIVE: continues with 0.9403 eV
```

**What This Means:**
- ✓ GetMeanFreePath detected polaron
- ✓ Calculated non-zero rate
- ✓ Set mean free path
- ✓ PostStepDoIt was called
- ✓ Energy loss applied
- ✓ Track continues with reduced energy

---

### ✗ Case 2: Polaron NOT Detected (BAD)

```
█████ [GetMeanFreePath Call #1] █████
  Particle: G4CMPDriftElectron
  E_kin: 1 eV
  Step#: 2
  Is Polaron? NO ✗                     ← NOT DETECTED!
  → SKIP: Not a polaron, returning DBL_MAX
█████ [GetMeanFreePath END] █████

(No PostStepDoIt output)                ← NEVER CALLED!
```

**What This Means:**
- ✗ GetMeanFreePath found IsPolaronTrack = false
- ✗ Returned DBL_MAX (no step limiting)
- ✗ G4 framework never calls PostStepDoIt
- ✗ Scattering never happens
- ✗ Energy never lost

---

### ✗ Case 3: Rate is Zero (BAD)

```
█████ [GetMeanFreePath Call #1] █████
  Particle: G4CMPDriftElectron
  E_kin: 1 eV
  Step#: 2
  Is Polaron? YES ✓                    ← Detected as polaron
  → Loading data for track...
  Γ_total: 0 Hz                        ← RATE IS ZERO!
  → Rate <= 0! Returning DBL_MAX
█████ [GetMeanFreePath END] █████
```

**What This Means:**
- ✓ Polaron is detected
- ✗ But scattering rate = 0
- Possible causes:
  - Temperature too low
  - Energy calculation incorrect
  - Rate model not initialized properly

---

## How to Read the Output

### Quick Checklist

Run your test and search for these patterns:

1. **Look for GetMeanFreePath calls:**
   ```
   grep "GetMeanFreePath Call" output.txt
   ```
   Should see multiple calls as simulation steps

2. **Check polaron detection:**
   ```
   grep "Is Polaron?" output.txt
   ```
   Should see "YES ✓" for polaron steps

3. **Check if PostStepDoIt executes:**
   ```
   grep "PostStepDoIt CALLED" output.txt
   ```
   Should see it called right after GetMeanFreePath returns good MFP

4. **Check energy loss:**
   ```
   grep "ENERGY LOSS" output.txt
   ```
   Should see decreasing energy values

---

## Test Commands

```bash
# Rebuild with debug output
cd /Users/quantum/Documents/Hole_Mass_tensor_G4CMP/library
make clean && make install

# Run and capture output to file
cd examples/charge
./g4cmpSimulation -m /Users/quantum/Documents/Claude/Projects/Polaron\ Downconversion/test_polaron_complete.mac > output.log 2>&1

# Analyze output
head -100 output.log                    # See first 100 lines
grep "GetMeanFreePath" output.log       # Show all MFP calls
grep "PostStepDoIt" output.log          # Show all PostStepDoIt calls
grep "ENERGY LOSS" output.log           # Show energy changes
tail -50 output.log                     # See final output
```

---

## Debugging Workflow

1. **Run test and capture output**
2. **Look for GetMeanFreePath output**
   - If you don't see it → IntraValley process isn't being registered
   - If you see "Is Polaron? NO" → PolaronFormation not marking track correctly
   - If you see "Is Polaron? YES" but "Γ_total: 0" → Rate model problem

3. **Look for PostStepDoIt output**
   - If you don't see it → GetMeanFreePath returning DBL_MAX
   - If you see it → Check for "ENERGY LOSS" lines

4. **Check energy values**
   - Should decrease by ~60 meV per optical scatter
   - Should drop to 0 after ~17 steps

---

## Color Legend

```
█████ ... █████        → GetMeanFreePath entry/exit boundaries
╔═══╗                  → PostStepDoIt entry
║ ║
╚═══╝                  → PostStepDoIt section boundaries
YES ✓                  → Good condition
NO ✗                   → Bad condition
→ SKIP / PROCESS       → Decision point
```

This makes scanning the output much easier!
