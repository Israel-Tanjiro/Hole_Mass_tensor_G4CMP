# Luke Scattering Testing Configuration

**Status:** ✓ Configuration complete for Luke-only testing  
**Date:** June 2026  
**File Modified:** `G4CMPPhysics.cc`

---

## Changes Made

### File: `G4CMP/library/src/G4CMPPhysics.cc`

#### Electrons (Line 205-216)

**BEFORE:**
```cpp
particle = edrift;
AddG4CMPProcess(tmStep, particle);
AddG4CMPProcess(luke, particle);
AddG4CMPProcess(ivScat, particle);  // ← Optical + Impurity scattering
AddG4CMPProcess(loEmission, particle);
...
```

**AFTER:**
```cpp
particle = edrift;
AddG4CMPProcess(tmStep, particle);
AddG4CMPProcess(luke, particle);
// DISABLED FOR LUKE TESTING: AddG4CMPProcess(ivScat, particle);  // Optical + Impurity disabled
AddG4CMPProcess(loEmission, particle);
...
```

#### Holes (Line 219-229)

**BEFORE:**
```cpp
particle = hdrift;
AddG4CMPProcess(tmStep, particle);
AddG4CMPProcess(luke, particle);
AddG4CMPProcess(loEmission, particle);
...
```

**AFTER:**
```cpp
particle = hdrift;
AddG4CMPProcess(tmStep, particle);
AddG4CMPProcess(luke, particle);
// DISABLED FOR LUKE TESTING: AddG4CMPProcess(ivScat, particle);  // Optical + Impurity disabled
AddG4CMPProcess(loEmission, particle);
...
```

---

## Process Configuration

### Electron and Hole Processes

| Process | Purpose | Status |
|---------|---------|--------|
| **tmStep** | Time stepper (required) | ✓ ENABLED |
| **luke** | Luke acoustic phonon emission | ✓ ENABLED |
| **ivScat** | Optical + Impurity scattering | ✗ **DISABLED** |
| **loEmission** | LO phonon emission (high E) | ✓ ENABLED |
| **bareToPolaron** | Bare→Polaron conversion | ✓ ENABLED |
| **driftB** | Boundary reflection | ✓ ENABLED |
| **recomb** | Recombination | ✓ ENABLED |
| **eLimit** | Track limiter | ✓ ENABLED |
| **trapping** | Trapping (if configured) | ✓ ENABLED |

---

## What to Expect During Luke-Only Testing

### Threshold Activation

**Luke scattering activates when:**
```
k > k_sound
where k_sound = (γ_sound · m* · v_sound) / ℏ
```

**Energy threshold for sapphire:**
```
E_threshold = (k_sound · ℏ)² / (2 · m*)
            ≈ 0.11 meV  (very low!)
```

This means Luke can emit phonons at almost any energy above ground state.

### Expected Behavior

**With Electric Field Applied:**
1. E-field accelerates carriers → increases k (momentum)
2. Once k > k_sound → Luke scattering becomes possible
3. Luke phonons emitted → carriers lose energy
4. E-field re-accelerates carriers
5. **Result:** Dynamic equilibrium between energy gain (E-field) and loss (Luke)

**At 1K Temperature:**
- Bose-Einstein population n_B ≈ 0 (phonons frozen)
- Only **spontaneous acoustic phonon emission** contributes to Luke rate
- Rate increases with carrier energy

### Observable Indicators of Luke Activation

1. **Phonon Production:**
   - Check for acoustic phonons (G4PhononTransSlow, G4PhononTransFast)
   - Should create many phonons as carriers lose energy via Luke
   - Count phonons vs. step number

2. **Energy Evolution:**
   - **WITHOUT E-field:** Energy should decrease (Luke scattering loss)
   - **WITH E-field:** Energy should increase/plateau (E-field gain > Luke loss)
   - Mean free path should change (Luke rate energy-dependent)

3. **Scattering Rate:**
   - Luke rate: Γ = (v_s / 3l₀) · (M-1)³ / M²
   - At E = 1 eV: Γ ≈ 8.56×10¹⁰ Hz (significant!)
   - Rate increases dramatically as M increases (E gets large)

4. **Track Diagnostics:**
   - Number of Luke scattering events
   - Momentum/energy changes per event
   - Phonon wavevectors (should be acoustic, not optical)

---

## Configuration Summary

### Enabled Processes

✓ **Luke Scattering** — Main process for testing  
✓ **LO Phonon Emission** — For completeness (high energy)  
✓ **Bare↔Polaron Conversion** — For low-energy carriers  
✓ **Standard Drift Processes** — Boundary, recombination, tracking  

### Disabled Processes

✗ **Optical Scattering (Fröhlich)** — Removed from IntraValley  
✗ **Impurity Scattering** — Removed from IntraValley  

### Why This Configuration?

**Testing Luke alone allows us to:**
1. Verify Luke threshold calculation (k > k_sound)
2. Confirm phonon emission mechanism works
3. Check energy-dependent scattering rate
4. Debug Luke-specific issues without optical/impurity complexity
5. Later, add optical back and test competition between mechanisms

---

## Next Steps

### 1. **Recompile G4CMP**
```bash
cd /path/to/G4CMP
make clean
make
```

### 2. **Run Simulation**
- Use electron/hole beam with **E-field applied**
- Initial carrier energy: 0.5 - 2.0 eV
- Temperature: 1K (cryogenic)
- Monitor phonon production

### 3. **Check Output**

**Expected:**
```
[Step 1] E = 0.5 eV → Luke active (k > k_sound)
         Phonons created: N_acoustic
         E_final = 0.45 eV  (energy loss)

[Step 2] E-field accelerates → E = 0.52 eV
         Luke still active
         Phonons created: N_acoustic
         
[Step N] E reaches equilibrium or accumulates
```

### 4. **Diagnostics to Check**

- [ ] Phonon count per step (should be non-zero)
- [ ] Acoustic vs. Optical phonon ratio (should be 100% acoustic)
- [ ] Energy loss per Luke event
- [ ] Mean free path variation with energy
- [ ] Track stops at low energy (< 0.11 meV threshold)

---

## Reverting to Full Physics

Once Luke testing is complete, re-enable IntraValley by changing:

```cpp
// DISABLED FOR LUKE TESTING: AddG4CMPProcess(ivScat, particle);
```

back to:

```cpp
AddG4CMPProcess(ivScat, particle);  // Re-enable Optical + Impurity
```

This will restore:
- Optical phonon scattering (59.7 meV threshold)
- Impurity elastic scattering
- Full Mathiessen's rule: Γ_total = Γ_optical + Γ_impurity + Γ_luke

---

## Critical Parameters for Luke Simulation

### Sapphire Constants
```
Sound velocity:          c_s = 11220 m/s
Acoustic deformation:    E1 = 19.0 eV
Density:                 ρ = 3987 kg/m³
Scattering length:       l₀ = 4.10 µm
Effective mass (electron): m* = 0.30 m_e
```

### Luke Threshold
```
k_sound = γ_sound · m* · c_s / ℏ
        = 1.00002 · (2.733e-31 kg) · (11220 m/s) / (1.0546e-34 J·s)
        = 2.897e9 m⁻¹

E_threshold = (k_sound · ℏ)² / (2 · m*)
            = 0.11 meV  (VERY LOW!)
```

---

## Testing Checklist

- [ ] G4CMP recompiled with changes
- [ ] InterValley (ivScat) disabled in physics
- [ ] Luke process still in registry
- [ ] E-field configured in geometry/physics
- [ ] Initial carrier energy > 1 eV
- [ ] Temperature set to 1K
- [ ] Phonon production monitoring enabled
- [ ] Simulation runs without errors
- [ ] Output shows acoustic phonon creation
- [ ] Energy evolution shows Luke scattering effects

---

## Document Location

**File:** `/G4CMP/library/src/G4CMPPhysics.cc`  
**Lines Changed:** 205-216 (electrons), 219-229 (holes)  
**Date Modified:** June 2026  
**Status:** Ready for testing ✓
