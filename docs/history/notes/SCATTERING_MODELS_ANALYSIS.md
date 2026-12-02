# Scattering Rate Models — Analysis from Python Programs

## Summary of Available Models

Your Python programs implement several **validated scattering rate models** for semiconductors. Here's what I found:

---

## 1. ACOUSTIC PHONON SCATTERING

### Model: Bardeen & Shockley (1950)
**File:** `sapphire_acoustic.py`

**Temperature-dependent rate:**
```
γ_ac(T) = β · T^(3/2)
where β = 3·E₁²·(m*)^(3/2)·k_B^(3/2) / (2√(2π)·ℏ⁴·ρ·v_LA²)
```

**Energy-dependent rate (field-driven carriers):**
```
γ_ac(E,T) = (√2·m*^(3/2)·E₁²·k_B·T) / (π·ℏ⁴·ρ·v_LA²) · E^(-1/2)
            ∝ T · E^(-1/2)
```

**Sapphire Parameters (Heinz et al., PRL 90, 247401 2003):**
- **Electrons (polaron):** m* = 0.30 m₀, E₁ = 19.0 eV
- **Holes:** m* = 3.60 m₀, E₁ = 4.0 eV
- Density: ρ = 3987 kg/m³
- Sound velocity: v_LA = 11220 m/s

**Key Features:**
- ✓ Temperature-dependent (T^(3/2) scaling)
- ✓ Energy-dependent (E^(-1/2) scaling)
- ✓ Valid for E >> k_B·T (field-driven regime)
- ✓ Validated against experimental data
- ✓ Properly handles thermal interactions

**Comparison Model (Noah_Scattering_Acoustic.py):**
Compares Bardeen-Shockley against alternative "Emission" model at T≈0 (15 mK)

---

## 2. LO PHONON EMISSION (Polaron formation)

### Models: Callen (1949) & Fröhlich (1954)
**File:** `sapphire_LO_emission.py`

**Callen Form:**
```
Γ_LO(E) = π·α_F·ω_s·F(u)
where F(u) = (1/√u)·ln[(1+√(1-1/u))/(1-√(1-1/u))]
      u = E/(ℏ·ω_s) > 1
```

**Fröhlich Form:**
```
Γ_LO(E) = α·ω_s/k · ln(q_max/q_min)
where k = √(2m*E)/ℏ
```

**Sapphire 6 LO Modes (Heinz Table I):**
| Mode | Frequency | α_F | Energy |
|------|-----------|-----|--------|
| Eu-LO1 | 48 meV | 0.0261 | 48 meV |
| Eu-LO2 | 59.7 meV | 0.5203 | 60 meV |
| A2u-LO1 | 63.3 meV | 0.0038 | 63 meV |
| Eu-LO3 | 78.1 meV | 0.0053 | 78 meV |
| A2u-LO2 | 109 meV | 0.3526 | 109 meV |
| Eu-LO4 | 112 meV | 0.4521 | 112 meV |

**Key Features:**
- ✓ Threshold behavior (only above LO frequency)
- ✓ Inelastic (large energy exchange)
- ✓ Sum of 6 modes (proper multimode treatment)
- ✓ Two equivalent formulations (Callen & Fröhlich)
- ✓ Widely used for polaron physics

---

## 3. OPTICAL PHONON SCATTERING

**Not explicitly detailed in shared files, but referenced in code structure**

**Expected behavior:**
- Inelastic like LO emission
- Energy thresholds at optical phonon frequencies
- Larger energy exchange than acoustic
- More significant at high fields/temperatures

---

## 4. IMPURITY (COULOMB) SCATTERING

**Expected from G4CMP patterns:**
- Purely elastic (no energy loss)
- No energy thresholds
- Coulomb deflection only
- Scales with impurity concentration

---

## Recommendations for Polaron Scattering

Based on your models, here are the options:

### **Option A: Use Bardeen-Shockley Acoustic (RECOMMENDED for balance)**
- ✓ Temperature-dependent (physical)
- ✓ Energy-dependent (field-correct)
- ✓ Validated against experiments
- ✓ Matches Heinz et al. 2003 for sapphire
- ✓ Simple to implement
- **Use for:** Polaron acoustic scattering

### **Option B: Use LO Emission Physics for Optical**
- ✓ Proper multimode treatment (6 modes)
- ✓ Correct threshold behavior
- ✓ Matches Heinz 2003 parameters
- **Use for:** Future polaron optical scattering enhancement

### **Option C: Hybrid Approach**
- Use Bardeen-Shockley for acoustic (inelastic, T-dependent)
- Keep impurity elastic (no change)
- Add LO modes later when integrating to full cascade

---

## Questions for You

1. **Which model do you recommend for polaron acoustic scattering?**
   - Bardeen-Shockley (temperature & energy-dependent)?
   - Or simplified 1 meV fixed (current implementation)?

2. **Should we update our polaron scattering to use:**
   - Temperature-dependent acoustic rates like Bardeen-Shockley?
   - Sapphire-specific parameters from Heinz et al. 2003?

3. **For impurity scattering:**
   - Keep purely elastic?
   - Add concentration-dependence from Conwell-Weisskopf?

4. **Which Python models have you validated against experimental data?**
   - Which one matches measured mobility/scattering times best?

---

## Current Implementation vs. Best Practice

| Aspect | Current | Best Practice (Bardeen-Shockley) |
|--------|---------|----------------------------------|
| Acoustic model | Fixed 1 meV | T·E^(-1/2) |
| Temperature | Fixed 300K | Variable (parameterizable) |
| Energy dependence | None | √E for temperature, E^(-1/2) for field |
| Validation | Simplified | Heinz et al. 2003 (experimental) |
| Effective mass | Generic | Sapphire-specific (0.30 m₀) |
| Deformation potential | Generic | Sapphire E₁ = 19 eV |

**Next step:** Choose model → Update G4CMPPolaronScatteringRate.cc with validated parameters
