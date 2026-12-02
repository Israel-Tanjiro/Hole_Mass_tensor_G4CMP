# Polaron Scattering Physics: Generalized Framework for Implementation

**Purpose:** Design a flexible, temperature- and material-dependent scattering framework  
**Status:** Physics discussion before coding  
**Date:** May 27, 2026

---

## DATA SUMMARY FROM CALCULATIONS

### Scattering Rates at T = 300K (Sapphire)

**ELECTRON POLARON (m* = 0.3 m_e):**
```
Energy   | Acoustic  | Impurity  | Total     | Impurity Dominates by
---------|-----------|-----------|-----------|---------------------
10 meV   | 0.02 THz  | 250 THz   | 250 THz   | 14,583×
20 meV   | 0.02 THz  | 88 THz    | 88 THz    | 3,646×
48 meV   | 0.04 THz  | 24 THz    | 24 THz    | 633×
50 meV   | 0.04 THz  | 22 THz    | 22 THz    | 583×
100 meV  | 0.05 THz  | 8 THz     | 8 THz     | 146×
500 meV  | 0.12 THz  | 0.7 THz   | 0.83 THz  | 5.8×
```

**HOLE POLARON (m* = 3.6 m_e):**
```
Energy   | Acoustic  | Impurity   | Total      | Impurity Dominates by
---------|-----------|------------|------------|----------------------
10 meV   | 0.06 THz  | 9,500 THz  | 9,500 THz  | 159,856×
20 meV   | 0.08 THz  | 3,359 THz  | 3,359 THz  | 39,964×
48 meV   | 0.13 THz  | 903 THz    | 903 THz    | 6,938×
50 meV   | 0.13 THz  | 850 THz    | 850 THz    | 6,394×
100 meV  | 0.19 THz  | 300 THz    | 301 THz    | 1,599×
500 meV  | 0.42 THz  | 27 THz     | 27 THz     | 63.9×
```

### Mean Free Paths (λ = v_polaron / Γ_total)

**Electron Polaron (v ≈ 100 km/s):**
```
10 meV:    λ = 0.4 nm    (confined!)
50 meV:    λ = 4.5 nm    (ballistic ~ few lattice constants)
100 meV:   λ = 12.6 nm   (starting to be significant)
500 meV:   λ = 121 nm    (macroscopic)
```

**Hole Polaron (v ≈ 30 km/s, slower):**
```
10 meV:    λ = 0.03 nm   (single scattering per nm!)
50 meV:    λ = 0.3 nm    (extremely confined)
100 meV:   λ = 0.9 nm    (essentially no ballistic transport)
500 meV:   λ = 11 nm     (still quite confined)
```

---

## PHYSICAL MECHANISMS

### Acoustic Phonon Scattering

**Physics:** Carrier couples to lattice vibrations through deformation potential

**Rate Formula (temperature-dependent):**
```
Γ_ac(E, T) = A_ac(m_eff) · √E_k · [1 + β_T·(T/T_D)]

where:
  A_ac(m_eff) = (D_a² · √m_eff) / (2π · ρ · v_s² · ℏ³)
  β_T ≈ 0.5    (temperature coefficient)
  T_D = Debye temperature (~1050K for Sapphire)
```

**Energy dependence:** Γ_ac ∝ √E
- At low E: weak scattering
- At high E: stronger scattering (more available phonon modes)

**Temperature dependence:** Γ_ac ∝ [1 + β_T·(T/T_D)]
- At T=0K: only quantum effects (weak)
- At T=300K: thermally populated phonons (moderate)
- At T=500K: enhanced phonon population (stronger)

**Type:** INELASTIC
- Energy loss per event: ΔE ≈ k_B·T ≈ 26 meV at 300K
- But small compared to carrier energy in cascade regime
- Dominant at high energies (100+ meV)

---

### Impurity Scattering

**Physics:** Coulomb interaction with ionized donors/acceptors in lattice

**Rate Formula (temperature-dependent via screening):**
```
Γ_imp(E, T, n_i) = A_imp(m_eff, n_i) · (1/√T) · (1/E_k^(3/2))

where:
  A_imp(m_eff, n_i) = (e⁴ · m_eff^(3/2) · n_i) / (8π² · ε₀² · ε_r² · ℏ³)
  √T factor = screening correction (Debye-Hückel)
  n_i = impurity concentration (cm⁻³)
```

**Energy dependence:** Γ_imp ∝ 1/E^(3/2)
- At low E: VERY STRONG scattering (inverse cubic root!)
- At high E: weak scattering
- **CASCADE DOMINATES CASCADE REGION** (10-50 meV)

**Temperature dependence:** Γ_imp ∝ 1/√T
- At T=0K: maximum scattering (no screening)
- At T=300K: moderate screening
- At T=500K: better screening, weaker scattering

**Type:** ELASTIC
- Energy loss: ZERO (Coulomb deflection only)
- Pure direction change (momentum transfer)
- Becomes increasingly important at low energies
- **DOMINATES for polarons formed from cascade**

---

## COMBINED SCATTERING: Mathiessen's Rule

**Total Rate:**
```
Γ_total(E, T) = Γ_ac(E, T) + Γ_imp(E, T)
```

**Physical interpretation:**
- Mechanisms act independently
- Mean free path: λ = v / Γ_total
- Relaxation time: τ = 1 / Γ_total

**Key physics for your cascade:**

Polaron forms at 48 meV with:
- Γ_ac(48 meV, 300K) = 0.04 THz (negligible)
- Γ_imp(48 meV, 300K) = 23.8 THz (dominant)
- Γ_total ≈ 23.8 THz (impurity-limited)

**Consequence:** Newly formed polaron is almost immediately scattered by impurities!

---

## GENERALIZATION: Parameters to Make Flexible

To build a general framework, these should be **inputs/parameters**, not hard-coded:

### 1. **Material Parameters**
```python
class MaterialParameters:
    # Acoustic scattering
    D_a: float          # Deformation potential (eV)
    v_s: float          # Sound velocity (m/s)
    rho: float          # Mass density (kg/m³)
    theta_D: float      # Debye temperature (K)
    
    # Impurity scattering
    epsilon_r: float    # Relative permittivity
    n_i: float          # Impurity concentration (cm⁻³)
    
    # Carrier properties
    m_eff: float        # Effective mass (in m_e units)
    v_polaron: float    # Polaron velocity (m/s)
```

**Examples:**
```
Sapphire:
  D_a = 10 eV, v_s = 8.5 km/s, ρ = 3.98 g/cm³
  epsilon_r = 9.3, n_i = 10¹⁴ cm⁻³
  theta_D = 1050 K

Germanium (if you expand later):
  D_a = 10 eV, v_s = 5.4 km/s, ρ = 5.32 g/cm³
  epsilon_r = 16.0, n_i = 10¹⁵ cm⁻³
  theta_D = 374 K
```

### 2. **Temperature-Dependent Functions**

```python
def acoustic_rate(E_k: float, m_eff: float, T: float, 
                  D_a: float, v_s: float, rho: float, theta_D: float) -> float:
    """
    Γ_ac(E, T) = A_ac(m_eff) · √E · [1 + β·T/θ_D]
    
    Parameters are decoupled - easy to swap materials or T
    """
    A_ac = compute_acoustic_prefactor(D_a, v_s, rho, m_eff)
    temp_factor = 1.0 + 0.5 * (T / theta_D)
    return A_ac * np.sqrt(E_k) * temp_factor

def impurity_rate(E_k: float, m_eff: float, T: float, n_i: float,
                  epsilon_r: float) -> float:
    """
    Γ_imp(E, T) = A_imp(m_eff, n_i) · (1/√T) · (1/E^(3/2))
    
    Screening correction built in - automatically accounts for T
    """
    A_imp = compute_impurity_prefactor(m_eff, n_i, epsilon_r)
    screening = np.sqrt(300.0 / T)  # Relative to 300K
    return A_imp * screening / (E_k ** 1.5)

def total_rate(E_k: float, m_eff: float, T: float, material: MaterialParameters) -> float:
    """Combined rate - just add both mechanisms"""
    return (acoustic_rate(E_k, m_eff, T, material.D_a, ...) +
            impurity_rate(E_k, m_eff, T, material.n_i, material.epsilon_r))
```

### 3. **Scattering Rate Model (G4CMP Style)**

```python
class G4CMPPolaronScatteringRate(G4CMPVScatteringRate):
    """
    General scattering rate model for polarons
    - Encapsulates material parameters
    - Computes Γ_total as function of (E_k, T)
    - Can be easily extended for other materials
    """
    
    def __init__(self, material: MaterialParameters):
        self.material = material
        self.fParamsLoaded = False
    
    def Rate(self, E_k: float, T: float = 300.0) -> float:
        """Return total scattering rate in Hz"""
        if E_k <= 0:
            return 0.0
        
        Γ_ac = self.acoustic_rate(E_k, T)
        Γ_imp = self.impurity_rate(E_k, T)
        
        return Γ_ac + Γ_imp
    
    def acoustic_rate(self, E_k: float, T: float) -> float:
        """Acoustic phonon mechanism"""
        # Delegated to modular function
        return acoustic_rate(E_k, self.material.m_eff, T, 
                            self.material.D_a, self.material.v_s, 
                            self.material.rho, self.material.theta_D)
    
    def impurity_rate(self, E_k: float, T: float) -> float:
        """Impurity scattering mechanism"""
        return impurity_rate(E_k, self.material.m_eff, T,
                            self.material.n_i, self.material.epsilon_r)
    
    def mean_free_path(self, E_k: float, T: float) -> float:
        """λ = v / Γ_total"""
        Γ = self.Rate(E_k, T)
        if Γ <= 0:
            return float('inf')
        return self.material.v_polaron / Γ
    
    def relaxation_time(self, E_k: float, T: float) -> float:
        """τ = 1 / Γ_total"""
        Γ = self.Rate(E_k, T)
        if Γ <= 0:
            return float('inf')
        return 1.0 / Γ
```

---

## TEMPERATURE VARIATIONS: What Changes?

### At T = 100K (Cold)
```
Acoustic: Γ_ac decreases by ~10% (less thermal phonons)
Impurity: Γ_imp increases by ~1.7× (better screening weakens)
Result: Impurity scattering even MORE dominant
```

### At T = 300K (Room temperature - our baseline)
```
Acoustic: baseline (reference)
Impurity: baseline (reference)
```

### At T = 500K (Hot)
```
Acoustic: Γ_ac increases by ~25% (more thermal phonons)
Impurity: Γ_imp decreases by ~1.3× (screening strengthens)
Result: Impurity still dominant, but gap closes slightly
```

**Temperature scaling functions:**
```
Γ_ac(T) ∝ [1 + 0.5·(T/1050)]
Γ_imp(T) ∝ √(300/T)
```

---

## PHYSICS INSIGHTS FOR YOUR DESIGN

### 1. **Scattering Activation (After Polaron Formation)**
Your requirement makes perfect sense:
- Bare carrier: dominated by LO phonon emission (cascade)
- Polaron: dominated by elastic impurity scattering (confinement)
- Clear transition at threshold (48 meV)

### 2. **Why Both Mechanisms Matter**
Even though impurity dominates at cascade energies:
- Acoustic becomes important at higher energies (if polaron gains energy from E-field later)
- Temperature dependence differs: one increases with T, other decreases
- Together they define transport properties

### 3. **Key Physics for Later**
When you add electrical field:
```
E-field accelerates: polaron gains energy
Scattering limits: ballistic mean free path λ
Transport: μ = e·τ/m_eff determines drift velocity

For your polarons at 50 meV:
  Electron: λ ≈ 4.5 nm (few scattering lengths before field accelerates enough)
  Hole: λ ≈ 0.3 nm (severely localized even with field)
```

---

## NEXT STEPS: CODE STRUCTURE

**Class hierarchy we should build:**

```
G4CMPVScatteringRate (abstract base)
  ↓
G4CMPPolaronScatteringRate (concrete implementation)
  ├─ MaterialParameters (Sapphire, Germanium, etc.)
  ├─ acoustic_rate(E, T)
  ├─ impurity_rate(E, T)
  └─ total_rate(E, T)
      ↓
G4CMPPolaronScattering (discrete process)
  ├─ GetMeanFreePath() [returns 0 to force trigger]
  ├─ PostStepDoIt() [samples scattering, updates direction/energy]
  └─ ChooseScatteringMechanism() [weighted by rates]
```

---

## DISCUSSION QUESTIONS

Before we code, what are your thoughts on:

1. **Temperature handling:** Should T be:
   - Global constant (from MaterialManager)?
   - Per-material property?
   - Per-track property (can vary with position)?

2. **Impurity concentration:** Should we:
   - Use fixed n_i = 10¹⁴ cm⁻³ (typical Sapphire)?
   - Make it material-dependent?
   - Make it spatially variable (doped regions)?

3. **Generalization scope:** For now, should we:
   - Focus ONLY on Sapphire?
   - Design framework that supports Germanium, GaAs, etc.?
   - Abstract material loading (like we did for LO cascade)?

4. **Scattering physics:**
   - Both mechanisms (acoustic + impurity)?
   - Or start with impurity-only since it dominates?

---

**Ready to design the code once we align on these physics details!**
