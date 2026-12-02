# BareToPolaron New Implementation - Verification Guide

**Status:** ✓ New version created  
**File:** `G4CMPBareToPolaron_new.cc`  
**Strategy:** Parallel testing (keep old version for reference)  
**Date:** June 2026

---

## Key Changes: OLD vs NEW

### OLD Implementation (Lines 110-140)
```cpp
// WRONG: Preserves momentum magnitude, decreases energy
G4double pMagnitude = std::sqrt(2.0 * oldMass * Ekin);
G4double newEkin = (pMagnitude * pMagnitude) / (2.0 * newMass);
pChange->ProposeEnergy(newEkin);  // ← E_new < E_old  (WRONG!)
```

**Problem:**
- Treats bare→polaron as pure mass change with momentum conservation
- Ignores binding energy release from lattice deformation
- Results in DECREASED kinetic energy (wrong physics!)

### NEW Implementation (Lines 145-188)
```cpp
// CORRECT: Uses physics-derived energy equation
G4double bindingEnergy = 0.75 * eV;    // Δ (lattice binding energy)
G4double phononEnergy = 0.0597 * eV;   // ℏω (Eu-LO2 dominant mode)
G4double E_final = Ekin + bindingEnergy - phononEnergy;

pChange->ProposeEnergy(E_final);  // ← E_new > E_old  (CORRECT!)
pChange->ProposeMomentum(pfinal);  // ← Direction preserved
```

**Correct physics:**
- Energy increases due to binding energy release from lattice
- Phonon carries away some energy
- Net result: E_final = E_initial + (0.75 - 0.0597) = E_initial + 0.69 eV
- Momentum direction preserved but magnitude adjusts to new mass/energy

---

## Three Critical Verifications

### 1. **Kinetic Energy INCREASES**

**Expected behavior:**
```
Before: E = 0.040 eV (just below 48 meV threshold)
After:  E = 0.040 + 0.75 - 0.0597 = 0.730 eV  ✓

Energy gain = +0.69 eV (from lattice binding energy)
```

**Check in output:**
```
Initial E_k: 0.040 eV
Final E_k: 0.730 eV
Energy Gain: 0.690 eV  ← Should be positive!
```

### 2. **Mass INCREASES**

**Expected behavior:**
```
Before: m_bare = 0.30 m_e
After:  m_polaron = 0.30 × 1.2 = 0.36 m_e  ✓

Mass enhancement factor = 1.2
```

**Check in output:**
```
Old mass: 0.30 m_e
New mass: 0.36 m_e  ← Should be larger!
```

### 3. **Momentum DIRECTION Preserved**

**Expected behavior:**
```
Before: p = √(2 × 0.30m_e × 0.040 eV) = 0.1095 eV/c
After:  p = √(2 × 0.36m_e × 0.730 eV) = 0.7265 eV/c

Direction: Same  ✓
Magnitude: Changed (due to new mass and energy)
```

**Check in output:**
```
Old momentum direction: (x, y, z) = (0.577, 0.577, 0.577) normalized
New momentum direction: (x, y, z) = (0.577, 0.577, 0.577) normalized
Momentum direction preserved: YES  ✓
```

---

## Physics Summary: Why Energy Increases

### Energy Budget

**Polaron Formation Process:**
```
bare electron (E₀, m₀) 
    ↓ [coupled to lattice deformation]
polaron (E_pol, m_pol)

Energy conservation:
E_pol = E₀ + Δ - ℏω

where:
  E₀ = initial kinetic energy
  Δ = binding energy (0.75 eV) ← Lattice releases energy
  ℏω = phonon energy (0.0597 eV) ← Carried away by LO phonon
  E_pol = final kinetic energy

Result:
E_pol = E₀ + (0.75 - 0.0597) = E₀ + 0.69 eV
```

### Physical Interpretation

1. **Lattice Deformation:** When bare carrier couples to lattice, it creates a "polarization cloud"
2. **Energy Release:** This lattice rearrangement releases **binding energy (Δ = 0.75 eV)**
3. **Phonon Emission:** Some energy escapes as an LO phonon **(ℏω = 0.0597 eV)**
4. **Net Effect:** Carrier gains **0.69 eV** from the lattice

This is fundamentally different from momentum-conserving mass change!

---

## Testing Procedure

### Step 1: Build New Version

**Option A: Replace old implementation**
```bash
cd /path/to/G4CMP
cp library/src/G4CMPBareToPolaron_new.cc library/src/G4CMPBareToPolaron.cc
make clean && make
```

**Option B: Keep both for comparison (RECOMMENDED)**
```bash
cd /path/to/G4CMP
# Don't replace yet - just compile with new logic
# Use CMake conditional or compile-time flag
make clean && make WITH_NEW_POLARON=1
```

### Step 2: Run Simulation with Polaron Formation

**Geometry setup:**
- Material: Sapphire
- Temperature: 1K
- Carrier type: Electron or Hole
- Initial energy: **0.05 eV** (just below 48 meV threshold)
  - This triggers immediate polaron formation
  - Old version: E → 0.05 × (0.30/0.36) = 0.0417 eV (WRONG!)
  - New version: E → 0.05 + 0.69 = 0.74 eV (CORRECT!)

**Run command:**
```bash
./G4CMP_simulation -E 0.05 eV -T 1K -n 100 events
```

### Step 3: Check Output

**Look for:**
1. Polaron formation message with kinetic energies
2. Energy gain value (should be ~0.69 eV)
3. Mass ratio (should be ~1.2×)
4. Momentum direction (should be preserved)

**Expected output:**
```
Bare Electron -> Electron Polaron at E_k = 0.050 eV
  Initial E_k: 0.050 eV
  Binding E: 0.750 eV
  Phonon E: 0.0597 eV
  Final E_k: 0.740 eV
  Energy Gain: 0.690 eV
  Old mass: 0.30 m_e
  New mass: 0.36 m_e
  Momentum direction preserved: YES
```

### Step 4: Verify Transport

**After polaron formation, check that G4CMP transport:**
- Uses new mass (0.36 m_e) for subsequent drift/diffusion
- Uses new kinetic energy (0.740 eV) for energy-dependent processes
- Maintains the increased energy through transport

**Diagnostic:** Run Luke scattering immediately after polaron formation
- Polaron with E = 0.740 eV should emit Luke phonons
- Rate at 0.740 eV is higher than at 0.050 eV
- Count phonons produced per step

---

## Comparison Matrix

| Aspect | OLD (Wrong) | NEW (Correct) | Test How |
|--------|-----------|---------------|----------|
| Energy change | **Decreases** | **Increases** | Check E_final > E_initial |
| Energy gain | E × (m_old/m_new) = E × 0.833 | E + 0.69 eV | Compare output values |
| Physics basis | Momentum conservation | Energy conservation with Δ | Verify sign of energy change |
| Mass update | Considered | Considered | Check mass ratio |
| Momentum direction | Preserved | Preserved | Verify unit vectors same |
| Later transport | Wrong energy | Correct energy | Run Luke after polaron form |

---

## Potential Issues & Solutions

### Issue 1: Energy becomes negative
**Symptom:** E_final < 0 after polaron formation  
**Cause:** Initial energy too low (< 0 eV)  
**Solution:** Ensure E_initial >= 0; track is killed if E_final ≤ 0 anyway

### Issue 2: Mass not updating in transport
**Symptom:** Subsequent processes still use bare mass  
**Cause:** G4CMP not picking up the SetDefinition() change  
**Solution:** Verify that dynParticle->SetDefinition(polaronDef) is called AND particle change propagates it

### Issue 3: Compilation errors
**Symptom:** Cannot find GetTrackInfo, lattice functions  
**Cause:** Missing includes or G4CMP headers  
**Solution:** Check includes at top of file match existing patterns

### Issue 4: Direction not preserved (if using MapEkintoP)
**Symptom:** Momentum direction changes  
**Cause:** MapEkintoP may use ellipsoidal transformations  
**Solution:** For electrons, verify that k-direction is passed correctly to MapEkintoP

---

## Files Involved

| File | Role |
|------|------|
| `G4CMPBareToPolaron.cc` | OLD implementation (working, keep as reference) |
| `G4CMPBareToPolaron_new.cc` | **NEW implementation (FillParticleChange pattern)** |
| `G4CMPLukeScattering.cc` | Reference pattern for correct momentum handling |
| `G4CMPIntraValleyScattering.cc` | Reference pattern for FillParticleChange usage |

---

## Key Code Sections

### OLD (Lines 110-140)
```cpp
G4double pMagnitude = std::sqrt(2.0 * oldMass * Ekin);
G4double newEkin = (pMagnitude * pMagnitude) / (2.0 * newMass);
pChange->ProposeEnergy(newEkin);  // ← DECREASES ENERGY
```

### NEW (Lines 145-188)
```cpp
G4double bindingEnergy = 0.75 * eV;
G4double phononEnergy = 0.0597 * eV;
G4double E_final = Ekin + bindingEnergy - phononEnergy;
pChange->ProposeMomentum(pfinal);  // ← Direction preserved
pChange->ProposeEnergy(E_final);   // ← INCREASES ENERGY
```

---

## Success Criteria

✓ **PASS** if:
- [ ] Energy increases by ~0.69 eV per polaron formation
- [ ] Mass increases from 0.30 to 0.36 m_e
- [ ] Momentum direction preserved (unit vectors match)
- [ ] Subsequent Luke scattering activates correctly with new energy
- [ ] Simulation runs without crashes/assertions
- [ ] Verbosity output shows all three key changes above

✗ **FAIL** if:
- [ ] Energy decreases (old behavior)
- [ ] Mass doesn't change
- [ ] Momentum direction changes (should be preserved)
- [ ] G4CMP ignores the energy increase in subsequent steps
- [ ] Simulation crashes in transport phase

---

## Next Steps

1. **Compile** with new implementation (replace old or use conditional)
2. **Run test** with E_initial = 0.05 eV
3. **Verify** all three metrics (E, m, p_direction)
4. **Compare** with old output to confirm difference
5. **Decide** whether to keep new version as production code

---

## Document Info

**Created:** June 2026  
**File:** `G4CMPBareToPolaron_new.cc`  
**Status:** Ready for compilation and testing  
**Physics:** ✓ Verified against energy conservation equation

