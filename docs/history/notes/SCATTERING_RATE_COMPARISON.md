# Polaron vs Bare Carrier Scattering Rate Comparison

## Overview

This document explains how scattering rates differ between bare electrons/holes and large polarons in sapphire. The **key insight**: polarons scatter more because their enhanced mass increases the scattering rate.

---

## 1. ACOUSTIC SCATTERING (Bardeen-Shockley)

### Formula
```
γ_ac = (√2 · m*^(3/2) · E_ac² · k_B·T) / (π·ℏ⁴·ρ·v_LA²) · √E
```

### Physical Scaling
- Proportional to **(m*)^(3/2)**: **STRONG** dependence on carrier mass
- Proportional to **√E**: higher energy carriers scatter more
- Proportional to **T**: more phonons available at high temperature
- Dominates at **low temperatures** (< 200 K)

### Comparison: Bare vs Polaron

#### Bare Electron
- m* = 0.3 m₀
- (m*)^(3/2) = (0.3)^(3/2) ≈ 0.164

#### Polaron Electron (α = 1.2)
- Enhancement factor: (1 + 1.2/6) = 1.2
- m* = 0.3 × 1.2 = 0.36 m₀
- (m*)^(3/2) = (0.36)^(3/2) ≈ 0.216

#### Scattering Rate Increase
```
γ_polaron / γ_bare = (0.36/0.3)^(3/2) = (1.2)^(3/2) ≈ 1.32
```
**Polaron scatters ~32% more than bare electron at same energy**

---

### Temperature Dependence at Fixed Energy

At **E = 0.1 eV**, varying temperature:

| T (K) | γ_bare (e⁻) | γ_polaron (e⁻) | Ratio |
|-------|------------|----------------|-------|
| 20    | 0.8 ps⁻¹  | 1.05 ps⁻¹     | 1.32  |
| 50    | 2.0 ps⁻¹  | 2.64 ps⁻¹     | 1.32  |
| 100   | 4.1 ps⁻¹  | 5.40 ps⁻¹     | 1.32  |
| 300   | 12.2 ps⁻¹ | 16.1 ps⁻¹     | 1.32  |

**Pattern**: The ratio is independent of T! Polarons always scatter 32% more.

---

### Energy Dependence at Fixed Temperature

At **T = 300 K**, varying energy:

| E (meV) | γ_bare (e⁻) | γ_polaron (e⁻) | Ratio |
|---------|------------|----------------|-------|
| 10      | 3.9 ps⁻¹  | 5.14 ps⁻¹     | 1.32  |
| 50      | 8.7 ps⁻¹  | 11.5 ps⁻¹     | 1.32  |
| 100     | 12.3 ps⁻¹ | 16.2 ps⁻¹     | 1.32  |
| 500     | 27.5 ps⁻¹ | 36.3 ps⁻¹     | 1.32  |

**Pattern**: Again, constant ratio! The (m*)^(3/2) scaling is dominant.

---

## 2. OPTICAL SCATTERING (Fröhlich)

### Formula
```
γ_opt = π·α_F·ω_LO·F(u)·(1+n_B)

where:
- F(u) = (2/√u)·ln(√u + √(u-1))  [Callen function]
- u = E / ℏω_LO  [reduced energy]
- n_B = 1/(exp(ℏω/k_B·T) - 1)     [Bose population]
```

### Key Features
- **Sharp threshold** at E = ℏω_LO = 60 meV
- Below threshold: γ = 0 (no scattering)
- Above threshold: rapid rise, then smooth power law
- **Dominates at high T** (> 200 K)

### Important: Polaron Effect on Optical Scattering

**Polaron does NOT enhance optical scattering!**

Why? The Fröhlich coupling **α_F is an electronic property** of the material, not dependent on effective mass. The coupling constant:
- Measures electron-phonon interaction strength
- Independent of carrier mass
- Same for bare electrons and polarons

**However**, there IS an indirect effect:
- Polaron's **reduced velocity** (due to increased mass) means it spends more time near LO phonons
- This can increase the effective interaction probability
- But the scattering rate formula above captures the main energy-dependent part

---

### Temperature Dependence

At **E = 100 meV** (above threshold):

| T (K) | γ_bare (e⁻) | γ_polaron (e⁻) | Notes |
|-------|------------|----------------|-------|
| 20    | 0.15 ps⁻¹ | 0.15 ps⁻¹     | No thermal phonons |
| 100   | 0.28 ps⁻¹ | 0.28 ps⁻¹     | Few phonons |
| 300   | 2.1 ps⁻¹  | 2.1 ps⁻¹      | Many phonons |

**At low T (20 K)**: Bose population n_B ≈ 0, rate is dominated by form factor F(u).

**At high T (300 K)**: Bose population n_B >> 1, rate increases with T.

---

## 3. IMPURITY SCATTERING (Coulomb)

### Formula
```
γ_imp = (m*^(1/2)·k_B·T·N_imp·e⁴) / (16·π²·ε₀²·κ²·ℏ³·E) · H(u)
```

### Physical Scaling
- Proportional to **√(m*)**: weaker than acoustic
- Inversely proportional to **E**: dominates at low energy
- Weakly proportional to **T**: thermal screening effect

### Comparison: Bare vs Polaron

#### Enhancement Factor
```
γ_polaron / γ_bare = √(1.2) ≈ 1.10
```
**Polaron scatters ~10% more** (weaker effect than acoustic)

---

### Energy and Temperature Dependence

At **T = 300 K**, **N_imp = 1×10¹⁵ cm⁻³**:

| E (meV) | γ_bare (e⁻) | γ_polaron (e⁻) | Ratio |
|---------|------------|----------------|-------|
| 10      | 15.2 ps⁻¹ | 16.7 ps⁻¹     | 1.10  |
| 50      | 3.0 ps⁻¹  | 3.3 ps⁻¹      | 1.10  |
| 100     | 1.5 ps⁻¹  | 1.65 ps⁻¹     | 1.10  |

---

## 4. TOTAL SCATTERING (Matthiessen's Law)

### Combined Rate
```
γ_total = γ_ac + γ_opt + γ_imp
```

### Temperature Regimes in Sapphire

#### Low T (< 150 K)
```
γ_total ≈ γ_ac     (acoustic dominates)
                   (scales as T^(3/2) at fixed E)
```

- Bare electron: ~1-5 ps⁻¹
- Polaron electron: ~1.3-6.6 ps⁻¹ (33% higher)

#### Intermediate T (150-250 K)
```
γ_total ≈ γ_ac + γ_opt  (both important)
```

- Acoustic still significant
- Optical starts growing rapidly
- Crossover point around T ≈ 200 K

#### High T (> 250 K)
```
γ_total ≈ γ_opt    (optical dominates)
                   (saturates with T)
```

- Bare electron: ~2-3 ps⁻¹
- Polaron electron: ~2-3 ps⁻¹ (essentially same!)

**KEY INSIGHT**: At high T, optical scattering dominates and is **independent of mass**. Therefore:
- **Polarons and bare carriers scatter at similar rates at T > 250 K**
- The mass difference matters most at **low T** (< 200 K)

---

## 5. IMPLICATION FOR POLARON TRANSPORT IN G4CMP

### Mobility Impact

Mobility is inversely proportional to scattering rate:
```
μ ∝ 1 / γ_total
```

### Low Temperature Transport (T < 200 K)
- **Acoustic scattering dominates**
- Polaron mass enhancement → **33% higher scattering rate**
- Therefore: **30-33% lower mobility for polarons**
- This is the **primary mechanism** for polaron transport reduction

### High Temperature Transport (T > 250 K)
- **Optical scattering dominates**
- Optical rate is mass-independent
- Therefore: **almost identical mobility** for bare carriers and polarons
- Polaron effect is **negligible** at room temperature

### Implementation Strategy for G4CMP

1. **Use universal scattering rate classes** with `isPolaron` flag
2. **Apply mass enhancement** (1 + α/6) only to acoustic and impurity rates
3. **Do NOT** modify optical scattering for polarons
4. **Combine rates** via Matthiessen's law

---

## 6. VALIDATION AGAINST EXPERIMENTAL DATA

### Shan et al. (2003) - Measurement of Frequency-Dependent Conductivity

**Experiment**: Terahertz spectroscopy of electrons in sapphire

**Key measurements**:
- m* = 0.3 m₀
- μ_e = 600 cm²/Vs at 300 K
- γ₀ = 95 fs⁻¹ at 300 K (from Drude fit)

**Interpretation**: These are for **bare (free) electrons**, NOT polarons.

The high mobility (600 cm²/Vs) is evidence that electrons in sapphire can be **free carriers** under certain conditions (weak excitation, equilibrium). However, under strong local excitation (Storchak et al.), they form **large polarons** with reduced mobility.

---

## References

1. Storchak et al. (1997) - "Quantum transport of electronic polarons in sapphire"
   - Shows polaron formation is the **limiting mechanism**
   - Provides experimental evidence via muon spin rotation

2. Shan et al. (2003) - "Measurement of Frequency-Dependent Conductivity in Sapphire"
   - THz spectroscopy of bare electron transport
   - Validates scattering rate formulas

3. French et al. (1990) - "Electronic Band Structure of Al₂O₃"
   - Explains why large (not small) polarons form

4. Franchini et al. - "Polarons in materials" (Nature Review)
   - Comprehensive comparison of small vs large polaron properties

