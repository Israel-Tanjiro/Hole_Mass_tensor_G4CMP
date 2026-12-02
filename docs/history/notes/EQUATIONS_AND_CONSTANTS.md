# Polaron Physics: Equations and Constants

## Quick Reference for Implementation

---

## 1. POLARON FORMATION

### Mass Enhancement
```
m*_polaron = m*_band × (1 + α/6)

For α = 1.2:
m*_polaron = 1.2 × m*_band
```

### Formation Energy (Stokes Shift)
```
ΔE_f = (50/512) × α² × ℏω_LO

For α = 1.2, ℏω_LO = 60 meV:
ΔE_f ≈ 0.43 meV  (from theory)
ΔE_f = 1.0 eV    (debug value, user-chosen)
```

### Polaron Radius (Weak Coupling)
```
r_p ≈ √(ℏ²/(2m*·α·ℏω_LO))

For electrons (m* = 0.3 m₀, α = 1.2):
r_p ≈ 1-2 nm  (10-20 lattice constants)
→ Large polaron (r_p >> a₀)
```

---

## 2. SCATTERING RATES

### Acoustic Phonon Scattering (Bardeen-Shockley)

**Formula:**
```
γ_ac = (√2 · m*^(3/2) · E_ac² · k_B·T) / (π·ℏ⁴·ρ·v_LA²) · √E
```

**Sapphire Constants:**
```
E_ac (deformation potential):
  Electrons: 8.0 eV
  Holes:     12.0 eV

ρ (density):        3980 kg/m³
v_LA (LA velocity): 11400 m/s
```

**Scaling:**
```
γ_ac ∝ (m*)^(3/2) · T^(1/2) · √E

Enhancement for α = 1.2:
γ_polaron / γ_bare = (1.2)^(3/2) ≈ 1.32
```

**Units:**
```
Input:  E [eV], T [K]
Output: γ [1/s]
Typical values: 1-30 ps⁻¹ at 300 K
```

---

### Optical (LO-Phonon) Scattering (Fröhlich)

**Formula:**
```
γ_opt = π · α_F · ω_LO · F(u) · (1 + n_B)

where:
F(u) = (2/√u) · ln(√u + √(u-1))  [Callen function]
u = E / ℏω_LO                     [reduced energy]
n_B = 1/(exp(ℏω_LO/k_B·T) - 1)    [Bose population]
```

**Sapphire Constants (6 LO modes):**
```
Mode  | ℏω_LO (meV) | α_F (Fröhlich)
------|-------------|---------------
  1   |    48       |    0.15
  2   |    50.2     |    0.12
  3   |    53.5     |    0.18
  4   |    54.6     |    0.14
  5   |    56.3     |    0.16
  6   |   112       |    0.22
```

**Threshold:**
```
Only scatters if E > ℏω_LO
Typical: E > 50 meV
```

**Scaling:**
```
At low T:  γ_opt ∝ F(u)          [form factor dominates]
At high T: γ_opt ∝ T · F(u)      [phonon population]

Enhancement for polarons: ×1.0 (unchanged!)
[Fröhlich coupling is independent of mass]
```

**Units:**
```
Input:  E [eV], T [K]
Output: γ [1/s]
Typical values: 0.1-3 ps⁻¹ at 300 K
```

---

### Impurity (Coulomb) Scattering

**Formula:**
```
γ_imp = (m*^(1/2) · k_B·T · N_imp · e⁴) / (16·π²·ε₀²·κ²·ℏ³·E) · H(u)

where:
H(u) ≈ ln(1 + u) / u    [Conwell-Weisskopf screening]
u = 24·π·ε₀·κ·k_B·T / (e²·N_imp)
```

**Sapphire Constants:**
```
κ (dielectric constant): 10.2
```

**Scaling:**
```
γ_imp ∝ √(m*) · T / E

Enhancement for α = 1.2:
γ_polaron / γ_bare = √(1.2) ≈ 1.10
```

**Typical Impurity Concentration:**
```
N_imp = 1×10¹⁵ cm⁻³ = 1×10²¹ m⁻³
(varies by sample purity)
```

**Units:**
```
Input:  E [eV], T [K], N_imp [m⁻³]
Output: γ [1/s]
Typical values: 1-20 ps⁻¹ at 300 K (depends on purity)
```

---

## 3. TRANSPORT PARAMETERS

### Effective Mass (Sapphire)

**Bare Carriers:**
```
Electrons: m_e* = 0.3 m₀
Holes:     m_h* = 3.6 m₀
```

**Polarons (α = 1.2):**
```
Electrons: m_e*_pol = 0.36 m₀
Holes:     m_h*_pol = 4.32 m₀
```

### Mobility

**Definition:**
```
μ = |q| / (m* · γ_total)

At 300 K, E ≈ 0.1 eV:
Bare electron: μ_e ≈ 600 cm²/Vs (from Shan et al.)
```

**Temperature Scaling:**
```
Low T (<200 K):   μ ∝ T^(-3/2)  (acoustic dominates)
High T (>200 K):  μ ∝ const      (optical saturates)
```

---

## 4. PHYSICAL CONSTANTS

### Universal
```
ℏ = 1.054571817 × 10⁻³⁴ J·s
e = 1.602176634 × 10⁻¹⁹ C
k_B = 1.380649 × 10⁻²³ J/K
ε₀ = 8.8541878128 × 10⁻¹² F/m
m_e = 9.1093837 × 10⁻³¹ kg
c = 299792458 m/s
```

### Useful Conversions
```
1 eV = 1.602176634 × 10⁻¹⁹ J
1 meV = 1.602176634 × 10⁻²² J
1 fs = 10⁻¹⁵ s
1 ps = 10⁻¹² s

Energy: eV
Momentum: keV/c
Temperature: K
Frequency: GHz (THz = 10¹² Hz)
```

### Sapphire (Al₂O₃)
```
Lattice constant: a₀ ≈ 4.76 Å
Crystal structure: trigonal (hexagonal)
Band gap: E_g ≈ 8.8 eV

Electron band width: 4 eV    (conduction band)
Hole band width:     8 eV    (valence band)
→ Both → large polarons (r_p >> a₀)

LO phonon frequency: ℏω_LO ≈ 60 meV (primary mode)
Sound velocity (LA): v_LA ≈ 11.4 km/s
Dielectric constant: κ ≈ 10.2
Density: ρ ≈ 3980 kg/m³
```

---

## 5. DIMENSIONLESS NUMBERS

### Fröhlich Coupling Constant
```
α = e² / (4πε₀κℏω_LO) × (m*/m_e)^(1/2) × (1/2m_e ω_LO)

For electrons in sapphire:
α ≈ 1.0 - 1.2  (weak coupling regime)
α < 1   → free carrier
1 < α < 3 → large polaron  ← Sapphire
α > 3   → small polaron
```

### Polaron Binding Energy
```
E_bind = (50/512) × α² × ℏω_LO

For α = 1.2, ℏω_LO = 60 meV:
E_bind ≈ 0.43 meV
```

### Coulomb Parameter (Impurity)
```
u = 24π·ε₀·κ·k_B·T / (e²·N_imp)

For T = 300 K, N_imp = 1×10²¹ m⁻³:
u ≈ 5-10 (strong screening)
```

---

## 6. TEMPERATURE REGIMES

### Sapphire Polaron Transport

```
T < 100 K:  
  Acoustic dominates
  γ_ac >> γ_opt
  Carrier mean free path: λ ≈ 1-10 nm
  Mobility limited by acoustic scattering

T ≈ 200 K:  (CROSSOVER)
  Acoustic and optical comparable
  γ_ac ≈ γ_opt
  Both mechanisms important

T > 250 K:  
  Optical dominates
  γ_opt >> γ_ac
  Mobility saturates (~constant with T)
  Polaron effect nearly invisible
  (optical rate independent of mass)
```

---

## 7. IMPLEMENTATION CHECKLIST

### Acoustic Scattering
- [ ] Mass dependency: (m*)^(3/2)
- [ ] Energy dependency: √E
- [ ] Temperature dependency: √T
- [ ] Polaron enhancement: ×1.32

### Optical Scattering
- [ ] Threshold check: E > ℏω_LO
- [ ] Callen function: F(u) = (2/√u)·ln(...)
- [ ] Bose population: n_B = 1/(exp(...) - 1)
- [ ] Polaron enhancement: ×1.0 (none!)
- [ ] Sum over 6 LO modes

### Impurity Scattering
- [ ] Mass dependency: √(m*)
- [ ] Energy dependency: 1/E
- [ ] Screening function: ln(1+u)/u
- [ ] Polaron enhancement: ×1.10

### Matthiessen's Law
- [ ] γ_total = γ_ac + γ_opt + γ_imp
- [ ] Check signs (all positive)
- [ ] Check units (all in 1/s)

---

## 8. REFERENCE PAPERS

**Theory:**
- Fröhlich (1954) - Polaron theory foundations
- Landau-Pekar (1948) - Polaron energy functional
- Bardeen-Shockley (1950) - Acoustic scattering
- Sio et al. (2019) - Ab initio polarons

**Sapphire Experiments:**
- French et al. (1990) - Band structure, large polaron argument
- Shan et al. (2003) - THz conductivity, bare electron mobility
- Storchak et al. (1997) - Muon data, polaron formation evidence

**Reviews:**
- Franchini et al. - "Polarons in materials" (Nature Reviews)
- Devereaux & Hackl - "Charge dynamics in cuprates" (RMP)

