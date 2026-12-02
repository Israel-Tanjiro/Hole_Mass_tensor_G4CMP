# Polaron Formation vs. Scattering: Complete Analysis

## THE KEY DISTINCTION

You have **TWO DIFFERENT PROCESSES** that are sometimes confused:

### 1. POLARON FORMATION (One-time event)
- **When:** Bare carrier energy drops below threshold (~48 meV in sapphire)
- **What:** Carrier couples to its own LO polarization cloud → becomes polaron
- **Mechanism:** LO phonon **emission** (Fröhlich coupling)
- **Models:** Callen (1949), Fröhlich (1954)
- **Modes involved:** All 6 LO modes of sapphire simultaneously
- **Purpose:** Define polaron state
- **Energy scale:** Large (48-112 meV per mode)

### 2. POLARON SCATTERING (Repeated events after formation)
- **When:** After polaron is formed, at every step
- **What:** Polaron loses energy, changes direction via collisions
- **Mechanism:** Acoustic + Optical + Impurity interactions
- **Models:** Bardeen-Shockley (acoustic), Fröhlich (optical), Conwell-Weisskopf (impurity)
- **Purpose:** Determine polaron dynamics
- **Energy scale:** Small (~1 meV per event)

---

## PHYSICAL INSIGHT

```
Energy domain:
  ↓ decreases
  
E > 200 K (optical threshold)
  ├─ Bare carrier emits LO phonons rapidly
  ├─ Cascades via LO emission
  └─ Reaches polaron formation region

E = 48 meV (polaron formation threshold)
  ├─ *** POLARON FORMS ***
  ├─ Coupling to all 6 LO modes
  └─ Transition: bare → polaron

E < 48 meV (polaron region)
  ├─ Acoustic scattering dominates (T < 200 K)
  ├─ Impurity scattering (elastic)
  ├─ Optical re-excitation (T-dependent)
  └─ Polaron thermalizes via small collisions
```

---

## TEMPERATURE DEPENDENCE: Which mechanism dominates?

### REGIME 1: Very Low Temperature (T < 50 K) — YOUR CASE (15 mK)
```
Scattering rate hierarchy:
  Impurity >> Acoustic >> Optical
  
Why:
  - Impurity: ∝ 1/E^(3/2), NO temperature threshold
  - Acoustic: ∝ T·E^(-1/2), weak at T=15mK  
  - Optical: ∝ exp(-ℏω_LO/kT), frozen out at T << ℏω_LO/k_B ≈ 700 K
  
Action: Use IMPURITY dominant + acoustic as correction
```

### REGIME 2: Low-Medium Temperature (50 K < T < 200 K)
```
Scattering rate hierarchy:
  Acoustic ≈ Impurity > Optical
  
Why:
  - Acoustic: γ_ac ∝ T^(3/2), growing with T
  - Impurity: still strong, but temperature-dependent screening
  - Optical: still frozen, exponential suppression
  
Action: Mix acoustic + impurity, use temperature-dependent formulas
```

### REGIME 3: Medium-High Temperature (200 K < T < 400 K)
```
Scattering rate hierarchy:
  Optical >> Acoustic ≈ Impurity
  
Why (from Heinz 2003 graph):
  - Optical: crosses acoustic at ~200 K (LO threshold)
  - Optical: dominates strongly above 250 K
  - Acoustic + Impurity: relatively flat
  
Action: Include optical scattering, becomes primary mechanism
```

---

## FORMATION vs. SCATTERING: Key Differences

| Aspect | FORMATION (LO Emission) | SCATTERING (Acoustic/Impurity) |
|--------|------------------------|--------------------------------|
| **When** | One-time at 48 meV | Repeated, every step |
| **Energy loss** | Large (48-112 meV) | Small (0-1 meV) |
| **Models** | Callen, Fröhlich | Bardeen-Shockley, Conwell |
| **Modes** | All 6 LO simultaneously | One dominant at a time |
| **Purpose** | Define polaron | Describe dynamics |
| **Temperature** | Activation energy | Determines rate scaling |
| **Implemented where** | G4CMPBareToPolaron.cc | G4CMPPolaronScattering.cc |
| **Equation** | γ_LO ∝ F(u) (threshold) | γ_ac ∝ T^(3/2), γ_imp ∝ 1/E^1.5 |

---

## CONFUSION POINT: "Should scattering use LO modes too?"

**NO, here's why:**

### Formation uses LO emission because:
```
Bare carrier (E > 48 meV) 
  → emits LO photons
  → couples to own polarization
  → becomes polaron
  
This is a PHASE TRANSITION (continuous → polaron)
All 6 modes participate in FORMING the coupled state
```

### Scattering uses Acoustic/Optical because:
```
Polaron (E < 48 meV, already coupled)
  → collides with lattice
  → loses energy to thermal bath
  → changes direction
  
This is PERTURBATION around the polaron state
Acoustic: small-energy quanta (easier to emit/absorb)
Impurity: elastic (no energy, just direction change)
Optical: re-excitation (polaron → polaron* + phonon, rare at low T)
```

**Analogy:** 
- Formation = Creating a water droplet from vapor (phase change)
- Scattering = Droplet bouncing off a surface (perturbation)

Different processes, different physics!

---

## RECOMMENDED IMPLEMENTATION

### At 15 mK (YOUR OPERATING POINT):

**Step 1: Polaron Formation** (in G4CMPBareToPolaron.cc) ✓ Already done
- Use Fröhlich LO emission model
- All 6 modes, proper thresholds
- Creates polaron when E < 48 meV

**Step 2: Polaron Scattering** (in G4CMPPolaronScattering.cc) → TO UPDATE
- Use **Impurity-dominated** model at 15 mK
- Add Acoustic as correction term
- Optical is negligible (frozen out)

**Formula for 15 mK:**
```
γ_total = γ_impurity + γ_acoustic

where:
  γ_impurity = A_imp / E^(3/2)  [elastic, dominant]
  γ_acoustic = B_ac · T · E^(-1/2)  [inelastic, small]

Ratio at 15 mK:
  γ_imp / γ_ac ≈ 100-1000× (impurity wins!)
```

---

## WHAT ABOUT OPTICAL SCATTERING FOR POLARONS?

**Good question!** Optical scattering of polarons:
- Exists in the physics
- But negligible at T < 200 K
- Can be added later when implementing high-T behavior
- For now: **ignore at 15 mK**

**Future enhancement:**
```python
if T > 200 K:
    include_optical_scattering()
else:
    # T < 200 K (your case)
    use_impurity_dominated()
    add_acoustic_correction()
```

---

## SUMMARY TABLE: What to use where?

| Process | Model | Temperature Range | Energy Scale | Status |
|---------|-------|-------------------|--------------|--------|
| **Formation** | Fröhlich LO | E > 48 meV | ~50-110 meV | ✓ Implemented |
| **Scattering (15 mK)** | Impurity | All T | ~1-10 meV | → TO UPDATE |
| **Scattering (15 mK)** | Acoustic (B-S) | All T | ~0.1-1 meV | → ADD |
| **Scattering (T>200K)** | Optical (Fröhlich) | T > 200 K | ~50-110 meV | → FUTURE |

---

## CONFUSION RESOLVED

**You asked:** "Should we use one mechanism for formation and another for scattering?"

**Answer:** **YES! And here's why:**

1. **Formation is about COUPLING** → Use LO model (how the polaron emerges)
2. **Scattering is about DYNAMICS** → Use Impurity/Acoustic (how polaron moves)

They're not competing—they're **sequential phases:**
```
Bare carrier
    ↓ (LO emission - Formation)
Polaron [state]
    ↓ (Impurity scattering - Scattering)
Polaron [moving/thermalizing]
```

At 15 mK: Impurity dominates scattering, not LO emission.

---

## ACTION ITEMS

1. **Update G4CMPPolaronScattering** with:
   - Impurity-dominated model (Conwell-Weisskopf)
   - Add Bardeen-Shockley acoustic as correction
   - Remove or de-emphasize fixed 1 meV approximation

2. **Keep G4CMPBareToPolaron** as-is:
   - Already uses proper Fröhlich LO model
   - Correct for formation physics

3. **Future:**
   - Parameterize temperature globally
   - Add optical scattering turn-on at T > 200 K
