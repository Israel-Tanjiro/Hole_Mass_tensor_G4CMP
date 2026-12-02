# Debug Output Added ✓

## What Was Added

### 1. **GetMeanFreePath Debug Output**

Shows every time GetMeanFreePath is called:

```
█████ [GetMeanFreePath Call #1] █████
  Particle: G4CMPDriftElectron
  E_kin: 1 eV
  Step#: 2
  Is Polaron? YES ✓              ← Key check!
  → Loading data for track...
  Γ_total: 488000 Hz             ← Scattering rate
  v_polaron: 10000 m/s
  λ (MFP): 20.5 µm               ← Mean free path
  Condition: NotForced
█████ [GetMeanFreePath END - SCATTERING WILL HAPPEN] █████
```

**Tracks:**
- ✓ Function entry/exit
- ✓ Particle type
- ✓ Current energy
- ✓ **Polaron status** (YES/NO)
- ✓ Scattering rate calculation
- ✓ Mean free path value

---

### 2. **PostStepDoIt Debug Output**

Shows every time scattering happens:

```
╔═══════════════════════════════════════════════════════════╗
║     [PostStepDoIt CALLED] Step #1
║ Particle: G4CMPDriftElectron
║ E_kin: 1 eV
║ Is Polaron? YES ✓              ← Confirmation
║ → PROCESSING SCATTERING
...
ENERGY LOSS: Optical loses 0.0597 eV : 1 eV -> 0.9403 eV
TRACK ALIVE: continues with 0.9403 eV
```

**Tracks:**
- ✓ Function called counter
- ✓ Energy at scattering
- ✓ **Polaron confirmation**
- ✓ Energy loss amount
- ✓ Final energy after loss

---

## How to Use Debug Output

### Quick Test

```bash
chmod +x /Users/quantum/Documents/Claude/Projects/Polaron\ Downconversion/run_debug_test.sh
/Users/quantum/Documents/Claude/Projects/Polaron\ Downconversion/run_debug_test.sh
```

This will:
1. Build G4CMP
2. Run simulation
3. Save output to `debug_output.log`
4. Show quick analysis of results

---

### Manual Test

```bash
# Build
cd /Users/quantum/Documents/Hole_Mass_tensor_G4CMP/library
make clean && make -j4 && make install

# Run with output capture
cd /Users/quantum/Documents/G4CMP_Mass_Hole_Tensor/G4CMP/examples/charge
./g4cmpSimulation -m /Users/quantum/Documents/Claude/Projects/Polaron\ Downconversion/test_polaron_complete.mac > output.log 2>&1

# Analyze
cat output.log                              # See full output
grep "GetMeanFreePath Call" output.log      # All MFP calls
grep "PostStepDoIt CALLED" output.log       # All scattering calls
grep "Is Polaron?" output.log               # Polaron detection
grep "ENERGY LOSS" output.log               # Energy changes
```

---

## What Each Output Line Tells You

### GetMeanFreePath

| Line | Meaning | If You Don't See It |
|------|---------|-------------------|
| `GetMeanFreePath Call #N` | Process called N times | GetMeanFreePath not invoked (process not registered) |
| `Is Polaron? YES ✓` | Carrier marked as polaron | Polaron marker not working |
| `Γ_total: XXX Hz` | Scattering rate calculated | Rate model returns zero |
| `λ (MFP): YY µm` | Step size set | Would only appear if rate > 0 |
| `SCATTERING WILL HAPPEN` | PostStepDoIt will execute | MFP was calculated |

### PostStepDoIt

| Line | Meaning | If You Don't See It |
|------|---------|-------------------|
| `PostStepDoIt CALLED` | Scattering triggered | GetMeanFreePath returned DBL_MAX |
| `Is Polaron? YES ✓` | Confirmed as polaron | Not marked correctly |
| `ENERGY LOSS: XXX` | Energy subtracted | Energy loss code not running |
| `TRACK ALIVE` | Track continues | Normal (unless energy exhausted) |
| `TRACK KILLED` | Track stopped | Energy went to zero |

---

## Diagnosis Flowchart

```
Does output show "GetMeanFreePath Call"?
├─ NO → IntraValley process not registered in G4CMPPhysics
├─ YES → Continue
   │
   Does output show "Is Polaron? YES"?
   ├─ NO → PolaronFormation not marking track (check G4CMPPolaronInfo)
   ├─ YES → Continue
      │
      Does output show "Γ_total: 0 Hz"?
      ├─ YES → Rate calculation failing (check IntraValleyRate)
      ├─ NO → Continue
         │
         Does output show "PostStepDoIt CALLED"?
         ├─ NO → GetMeanFreePath returned DBL_MAX (rate problem)
         ├─ YES → Continue
            │
            Does output show "ENERGY LOSS"?
            ├─ NO → ProposeLocalEnergyDeposit not working
            ├─ YES → ✓ WORKING! Check energy values decrease correctly
```

---

## Expected Output Sequence

**Step 1 - Bare carrier (no polaron):**
```
█████ [GetMeanFreePath Call #1] █████
  Is Polaron? NO ✗
  → SKIP: Not a polaron, returning DBL_MAX
█████ [GetMeanFreePath END] █████
```
(No PostStepDoIt)

**Step 2-10 - Bare carrier losing energy to Luke:**
```
(Bare carrier processes, no IntraValley output)
```

**Step 11 - Polaron formed (energy < threshold):**
```
[PolaronFormation::PostStepDoIt] START
...
[PolaronFormation::PostStepDoIt] END

█████ [GetMeanFreePath Call #2] █████
  Is Polaron? YES ✓
  Γ_total: 488000 Hz
  λ (MFP): 20.5 µm
█████ [GetMeanFreePath END - SCATTERING WILL HAPPEN] █████

╔═══════════════════════════════════════════════════════════╗
║     [PostStepDoIt CALLED] Step #1
║ Is Polaron? YES ✓
║ → PROCESSING SCATTERING
ENERGY LOSS: Optical loses 0.0597 eV : 1 eV -> 0.9403 eV
```

**Step 12-28 - Polaron scattering (repeats ~17 times):**
```
█████ [GetMeanFreePath Call #3] █████
  Is Polaron? YES ✓
  Γ_total: 488000 Hz
  λ (MFP): 20.5 µm
█████ [GetMeanFreePath END - SCATTERING WILL HAPPEN] █████

╔═══════════════════════════════════════════════════════════╗
║     [PostStepDoIt CALLED] Step #2
║ Is Polaron? YES ✓
ENERGY LOSS: Optical loses 0.0597 eV : 0.9403 eV -> 0.8806 eV
```

**Eventually - Track killed when energy exhausted:**
```
║ Is Polaron? YES ✓
║ → PROCESSING SCATTERING
  *** KILLED: E_initial <= E_loss ***
     Depositing 0.051 eV
TRACK KILLED
```

---

## Files with Debug Output

1. **G4CMPIntraValleyScattering.cc**
   - GetMeanFreePath: Comprehensive entry/exit debug
   - PostStepDoIt: Call counter + polaron check

2. **test_polaron_complete.mac**
   - Sets `/g4cmp/verbose 2` for maximum output

---

## Key Diagnostic Points

Look for these specific lines to diagnose issues:

✓ **Good Signs:**
- `Is Polaron? YES ✓` appears in GetMeanFreePath
- `PostStepDoIt CALLED` appears after GetMeanFreePath
- `ENERGY LOSS` shows decreasing energy values
- Multiple scattering cycles (not just 1-2 events)

✗ **Bad Signs:**
- `Is Polaron? NO ✗` in GetMeanFreePath
- No `PostStepDoIt CALLED` output
- No `ENERGY LOSS` lines
- Only 1 event then nothing

**Ready to debug!** 🔍
