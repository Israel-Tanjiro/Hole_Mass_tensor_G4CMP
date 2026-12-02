# BareToPolaron_new.cc - Testing Checklist

## Three Things to Verify

### ✓ Check 1: Kinetic Energy INCREASES

**What should happen:**
- Initial energy: **0.05 eV** (below threshold)
- Final energy: **0.74 eV** (after formation)
- Energy gain: **+0.69 eV** ← This is the key!

**In simulation output:**
```
Initial E_k: 0.050 eV
Final E_k: 0.740 eV  ✓ Increased!
Energy Gain: 0.690 eV  ✓ Positive!
```

**What the old version would show (WRONG):**
```
Initial E_k: 0.050 eV
Final E_k: 0.0415 eV  ✗ Decreased!
Energy Gain: -0.0085 eV  ✗ Negative!
```

---

### ✓ Check 2: Mass INCREASES

**What should happen:**
- Bare electron mass: **0.30 m_e**
- Polaron mass: **0.36 m_e** (1.2× enhancement)
- Ratio: **0.36 / 0.30 = 1.2** ✓

**In simulation output:**
```
Old mass: 0.30 m_e
New mass: 0.36 m_e  ✓ Increased by factor 1.2
```

---

### ✓ Check 3: Momentum Direction PRESERVED

**What should happen:**
- Momentum direction should NOT change
- Unit vectors should be identical
- Example: (0.577, 0.577, 0.577) → (0.577, 0.577, 0.577)

**In simulation output:**
```
Momentum direction preserved: YES  ✓
```

---

## Step-by-Step Testing

### Step 1: Compile New Version

**Option A: Quick test (replace old with new)**
```bash
cd /path/to/G4CMP

# Backup old version
cp library/src/G4CMPBareToPolaron.cc library/src/G4CMPBareToPolaron.cc.old

# Use new version
cp library/src/G4CMPBareToPolaron_new.cc library/src/G4CMPBareToPolaron.cc

# Rebuild
make clean
make
```

**Option B: Safe test (compile without replacing)**
```bash
# Keep both files, modify CMakeLists.txt to use _new.cc
# Or manually compile with the new implementation
```

---

### Step 2: Run Simulation

**Set up carrier with energy BELOW threshold:**
```bash
# Initial energy: 0.05 eV (below 48 meV threshold)
# This triggers immediate polaron formation in PostStepDoIt

./your_simulation \
  -particle electron \
  -energy 0.05 eV \
  -temperature 1K \
  -nevents 1
```

**Expected output in console:**
```
Bare Electron -> Electron Polaron at E_k = 0.050 eV
  Initial E_k: 0.050 eV
  Binding E: 0.750 eV
  Phonon E: 0.0597 eV
  Final E_k: 0.740 eV
  Energy Gain: 0.690 eV  ← THIS IS THE KEY TEST!
  Old mass: 0.30 m_e
  New mass: 0.36 m_e
  Final momentum: 0.437 eV/c
  Momentum direction preserved: YES
```

---

### Step 3: Verify Energy Conservation

**Calculate manually:**
```
E_final = E_initial + Δ - ℏω
E_final = 0.05 + 0.75 - 0.0597
E_final = 0.740 eV  ✓ Matches output!

Energy gain = E_final - E_initial = 0.690 eV  ✓ Matches output!
```

---

### Step 4: Check Subsequent Transport

**After polaron formation, check that G4CMP uses NEW values:**

1. **New kinetic energy (0.74 eV):**
   - Should be used in all subsequent scattering rate calculations
   - Luke rate at 0.74 eV ≈ higher than at 0.05 eV
   - Test: Compare Luke emission rates before/after

2. **New mass (0.36 m_e):**
   - Should be used in drift velocity calculations
   - Test: Check velocity magnitude after formation

3. **New particle definition (polaron):**
   - BareToPolaron process should reject polaron (IsApplicable returns false)
   - Test: Run track through multiple steps, only one formation event

---

## Expected vs Actual Values

### Energy Balance

| Quantity | Value | Source |
|----------|-------|--------|
| Initial KE | 0.050 eV | Input |
| Binding energy (Δ) | 0.750 eV | Sapphire polaron binding |
| Phonon energy (ℏω) | 0.0597 eV | Eu-LO2 mode (59.7 meV) |
| **Final KE** | **0.740 eV** | E_i + Δ - ℏω |
| **Energy gain** | **+0.690 eV** | Lattice energy transfer |

### Mass Ratio

| Quantity | Value | Notes |
|----------|-------|-------|
| Bare mass | 0.30 m_e | Electron effective mass |
| Polaron mass | 0.36 m_e | Enhancement factor 1.2 |
| Ratio | 1.2 | m_polaron / m_bare |

### Momentum

| Quantity | Old (Wrong) | New (Correct) |
|----------|------------|---------------|
| p_magnitude | 0.173 eV/c | 0.437 eV/c |
| Direction | Same | Same ✓ |
| Energy consistency | E = p²/(2m) gives 0.0415 eV | E = p²/(2m) gives 0.74 eV ✓ |

---

## Debugging: What Could Go Wrong

### Problem 1: Energy not increasing
**Possible cause:** 
- Energy calculation incorrect
- Binding energy value wrong
- Phonon energy hardcoded incorrectly

**Fix:**
- Verify E_final = Ekin + 0.75 - 0.0597 = Ekin + 0.69
- Check output matches this formula

### Problem 2: Mass not changing
**Possible cause:**
- Particle definition not changed
- G4CMP using old particle info

**Fix:**
- Verify SetDefinition() call succeeded
- Check particle name in output: should say "electron_polaron"

### Problem 3: Momentum direction changed
**Possible cause:**
- Using MapEkintoP incorrectly for electrons
- K-space transformation error

**Fix:**
- Verify pfinal.unit() == momentum.unit()
- For holes, use simpler formula: p = √(2 m E)

### Problem 4: Compilation errors
**Possible cause:**
- Missing headers (lattice, track info)
- CMake not finding new file

**Fix:**
- Check all includes match existing patterns
- Verify file copied to correct directory

---

## Success Criteria: PASS or FAIL?

### ✓ PASS: All three checks true
- [ ] Energy INCREASED by ~0.69 eV
- [ ] Mass INCREASED from 0.30 to 0.36 m_e  
- [ ] Momentum direction PRESERVED

### ✗ FAIL: Any of these true
- [ ] Energy decreased (old behavior)
- [ ] Mass stayed same or decreased
- [ ] Momentum direction changed
- [ ] Output values don't match calculation
- [ ] Simulation crashes

---

## After Testing

### If PASS:
1. Verify subsequent Luke scattering works with new energy
2. Compare old vs new output for the three metrics
3. Decision: Keep new as production (replace old) or use both

### If FAIL:
1. Check debug output line by line
2. Verify E_final calculation
3. Check if lattice functions available/correct
4. Look for edge cases (negative energy, etc.)

---

## Quick Command Reference

```bash
# Compile
cd /path/to/G4CMP
make clean && make

# Run test
./sim -particle electron -energy 0.05eV -temp 1K -n 1

# Compare old vs new
diff G4CMPBareToPolaron.cc.old G4CMPBareToPolaron.cc

# Search output for key values
grep "Energy Gain" output.log
grep "Old mass" output.log
grep "Momentum direction" output.log
```

---

## Document Location

- **Implementation:** `/path/to/G4CMP/library/src/G4CMPBareToPolaron_new.cc`
- **Old Version (reference):** `/path/to/G4CMP/library/src/G4CMPBareToPolaron.cc.old`
- **Physics Guide:** `POLARON_PHYSICS_COMPARISON.txt`
- **Detailed Verification:** `BARETOPOLARON_NEW_VERIFICATION.md`

---

**Status:** Ready for testing ✓  
**Date:** June 2026
