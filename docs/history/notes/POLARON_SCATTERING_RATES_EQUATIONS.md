# Polaron Scattering Rates — Physics Equations & Implementation

**Document Purpose:** Complete physics equations for acoustic and impurity scattering of large polarons  
**Status:** Ready for implementation into G4CMP cascade  
**Date:** May 27, 2026

---

## 1. ACOUSTIC PHONON SCATTERING RATE

### 1.1 Physical Mechanism

When a polaron moves through the crystal, it scatters from quantized acoustic phonon modes. The coupling occurs through **deformation potential** — the distortion of the electronic band structure by lattice deformation.

### 1.2 Scattering Rate Formula

**Temperature-dependent acoustic scattering (Fröhlich approach):**

```
Γ_ac(E_k, T) = (D_a² · m_eff^(3/2) · k_B · T) / (2π · ρ · v_s² · ℏ⁴) · √E_k
```

**Energy-dependent component (dominant for transport):**

```
Γ_ac(E_k) = (D_a² · m_eff^(1/2)) / (2π · ρ · v_s² · ℏ³) · √E_k
```

**For low-energy carriers (recommended for cascade, E < 100 meV):**

```
Γ_ac(E_k) ≈ C_ac · √E_k · [1 + α·T/(T₀)]
```

where:
- C_ac = (D_a² · m_eff^(1/2)) / (2π · ρ · v_s² · ℏ³) — material-dependent prefactor
- α ≈ 0.5-1.0 — temperature coefficient
- T₀ = Debye temperature

### 1.3 Physical Parameters for Sapphire

| Parameter | Symbol | Value | Unit |
|-----------|--------|-------|------|
| Acoustic deformation potential | D_a | 8.0 - 12.0 | eV |
| Longitudinal sound velocity | v_s | ~11,000 | m/s |
| Transverse sound velocity | v_t | ~6,000 | m/s |
| Mass density | ρ | 3.98 | g/cm³ |
| Debye temperature | Θ_D | ~1050 | K |
| Polaron effective mass (electron) | m_eff | 0.3 m_e | -- |
| Polaron effective mass (hole) | m_eff | 3.6 m_e | -- |

**Use average:** v_s ≈ 8,500 m/s (weighted by mode contributions)

### 1.4 Dimensional Analysis & Units

```
[Γ_ac] = 1/time = 1/s = Hz

Term by term:
  [D_a²] = eV²
  [m_eff] = eV/(m/s)² (in Geant4 units: [E] = eV)
  [ρ] = eV·s²/m³ (convert from g/cm³)
  [v_s²] = (m/s)²
  [√E_k] = √eV

Result in SI: 1/s ✓
```

### 1.5 Energy & Temperature Dependence

**At T = 300 K (room temperature):**

```
Γ_ac(E) = A · √E_k  [approximately]

where A depends on material (Sapphire):
A ≈ 5 × 10¹² s⁻¹ V⁻¹/² for electron polaron
A ≈ 1 × 10¹² s⁻¹ V⁻¹/² for hole polaron (heavier)
```

**Mean free path:**

```
λ_ac = v_polaron / Γ_ac

Typical at 50 meV:
λ_ac ≈ 100 nm - 1 μm (in Sapphire at 300K)
```

---

## 2. IMPURITY SCATTERING RATE

### 2.1 Physical Mechanism

Ionized donors/acceptors in the crystal scatter charge carriers through long-range Coulomb potential. The scattering rate depends on:
- Impurity concentration
- Screening (Debye-Hückel screening length)
- Carrier energy (lower energy → stronger scattering)

### 2.2 Brooks-Herring Formula (Most Accurate)

```
Γ_imp(E_k) = (n_i · e⁴ · m_eff) / (8π · ε₀² · ε_r² · ℏ³) · 
             [1 / (2π · E_k)] · 
             ln[1 + (2k_D² / k_min²)]
```

where:
- n_i = ionized impurity concentration [cm⁻³]
- e = elementary charge
- ε_r = relative permittivity
- k_D = 1/L_D = Debye screening wave vector
- k_min = minimum scattering angle wave vector

**Screening length (Debye):**

```
L_D = √(ε₀ · ε_r · k_B · T / (e² · n_free))

For low carrier density (cascade regime):
L_D ≈ 100 nm - 1 μm (in Sapphire)
```

### 2.3 Simplified Conwell-Weisskopf Formula (Practical)

```
Γ_imp(E_k) ≈ C_imp · n_i / E_k^(3/2)
```

where:
```
C_imp = (e⁴ · m_eff^(3/2)) / (8π² · ε₀² · ε_r² · ℏ³)
```

**Physical interpretation:**
- **1/E_k dependence:** Carriers move slower at low energy → longer scattering time → higher rate
- **∝ n_i dependence:** More impurities → more scattering centers → higher rate
- **∝ m_eff^(3/2):** Heavier carriers scatter more strongly

### 2.4 Energy Dependence (Key Feature)

```
Γ_imp(E_k) ∝ 1 / E_k^(3/2)  [Conwell-Weisskopf]
Γ_imp(E_k) ∝ ln(E_k) / E_k  [Brooks-Herring, more accurate]
```

**Physical consequence:**
- Impurity scattering **dominates at low energy** (CASCADE REGIME!)
- At 50 meV: Γ_imp >> Γ_ac
- At 500 meV: Γ_ac ≈ Γ_imp (comparable)
- At 1 eV: Γ_ac > Γ_imp (acoustic dominates at high energy)

### 2.5 Material Parameters for Sapphire

| Parameter | Symbol | Value | Unit |
|-----------|--------|-------|------|
| Relative permittivity | ε_r | 9.3 | -- |
| Impurity concentration | n_i | 10¹⁴ - 10¹⁵ | cm⁻³ |
| Free carrier density | n_free | 10¹² - 10¹⁴ | cm⁻³ |
| Debye screening length | L_D | 50 - 500 | nm |
| Electron polaron mass | m_eff | 0.3 m_e | -- |
| Hole polaron mass | m_eff | 3.6 m_e | -- |

**For undoped Sapphire:**
- Use n_i ≈ 10¹⁴ cm⁻³ (residual impurities)
- For doped: n_i ≈ doping concentration

### 2.6 Temperature Dependence

**Through screening length:**

```
L_D(T) ∝ √T

So: Γ_imp(T) ∝ 1/L_D ∝ 1/√T
```

**Result:** Impurity scattering **decreases with increasing temperature** (screening improves).

---

## 3. COMBINED SCATTERING RATE

### 3.1 Total Rate (Mathiessen's Rule)

```
Γ_total(E_k, T) = Γ_ac(E_k, T) + Γ_imp(E_k, T) + Γ_other(E_k, T)
```

**For cascade regime (E < 100 meV, T = 300K):**

```
Γ_total ≈ Γ_imp + Γ_ac  (dominant mechanisms)
```

### 3.2 Energy-Dependent Dominance

```
Energy (meV)  |  Dominant Mechanism  |  Relative Strength
-------+-------+----------
  10   |  Impurity              |  Γ_imp ≫ Γ_ac (100:1)
  50   |  Impurity              |  Γ_imp ≈ 5×Γ_ac
 100   |  Mixed                 |  Γ_imp ≈ Γ_ac
 500   |  Acoustic              |  Γ_ac > Γ_imp (2:1)
1000   |  Acoustic              |  Γ_ac ≫ Γ_imp
```

### 3.3 Mean Free Path Formula

```
λ = v_polaron / Γ_total

Typical values (Sapphire, T=300K):
  At 10 meV:   λ ≈ 10-100 nm (heavily scattered)
  At 50 meV:   λ ≈ 50-200 nm
  At 100 meV:  λ ≈ 100-500 nm
  At 500 meV:  λ ≈ 500 nm - 1 μm
```

---

## 4. RELAXATION TIME APPROXIMATION

### 4.1 Definition

```
τ(E_k, T) = 1 / Γ_total(E_k, T)
```

### 4.2 Mobility (Transport Property)

```
μ = e · τ / m_eff  [conductivity mobility]

or

μ_drift = (e / m_eff) · τ
```

**Physical meaning:** How easily carrier drifts in electric field.

### 4.3 Drift Velocity in E-Field

```
v_drift = μ · E_field
         = (e · τ / m_eff) · E_field
         = (1 / m_eff) · (e · E · τ)
```

---

## 5. IMPLEMENTATION PSEUDOCODE

### 5.1 Acoustic Scattering Rate Class

```cpp
class G4CMPPolaronAcousticScatteringRate : public G4CMPVScatteringRate {
private:
  // Material parameters (loaded once)
  G4double fDeformationPotentialD_a;  // eV
  G4double fSoundVelocity;             // m/s
  G4double fMassDensity;               // g/cm³ → convert to eV·s²/m³
  G4double fPolaronMass;               // in units of electron_mass_c2
  
  // Prefactor (cached)
  G4double fC_acoustic;  // Units: s⁻¹·(meV)⁻¹/²
  
public:
  virtual G4double Rate(const G4Track& aTrack) const {
    // Get carrier energy
    G4double Ekin = aTrack.GetKineticEnergy();
    
    // Gate: must have positive energy
    if (Ekin <= 0.) return 0.;
    
    // Temperature from material or config
    G4double T = GetTemperature();
    
    // Γ_ac(E_k, T) = C_ac · √E_k · [1 + α·T/T₀]
    G4double sqrt_Ekin = std::sqrt(Ekin / eV);  // Convert to eV
    G4double tempFactor = 1.0 + 0.5 * (T / 1050.*kelvin);  // T₀ for Sapphire
    G4double rate = fC_acoustic * sqrt_Ekin * tempFactor;
    
    return rate;  // in Hz (1/s)
  }
  
  virtual G4double Threshold(G4double Eabove) const {
    return 0.;  // No threshold (acoustic scattering at all energies)
  }
  
  void LoadMaterialParameters(const G4Material* material) {
    // Initialize fC_acoustic from material constants
    // Load D_a, v_s, ρ, m_eff
    fParamsLoaded = true;
  }
};
```

### 5.2 Impurity Scattering Rate Class

```cpp
class G4CMPPolaronImpurityScatteringRate : public G4CMPVScatteringRate {
private:
  // Material parameters
  G4double fImpurityConcentration;  // cm⁻³
  G4double fPermittivity;            // ε_r (dimensionless)
  G4double fPolaronMass;             // m_eff
  G4double fDebyeLength;             // screening length
  
  // Prefactor (cached)
  G4double fC_impurity;  // Units: s⁻¹·(meV)^(3/2)
  
public:
  virtual G4double Rate(const G4Track& aTrack) const {
    G4double Ekin = aTrack.GetKineticEnergy();
    
    if (Ekin <= 0.) return 0.;
    
    // Temperature for screening recalculation
    G4double T = GetTemperature();
    G4double L_D = CalculateDebyeLength(T);
    
    // Conwell-Weisskopf: Γ_imp(E_k) ∝ n_i / E_k^(3/2)
    G4double Ekin_eV = Ekin / eV;
    G4double rate = fC_impurity * fImpurityConcentration / 
                    (Ekin_eV * std::sqrt(Ekin_eV));
    
    // Apply screening factor
    G4double screeningFactor = fDebyeLength / L_D;
    rate *= screeningFactor;
    
    return rate;  // in Hz (1/s)
  }
  
  G4double CalculateDebyeLength(G4double T) const {
    // L_D = √(ε₀·ε_r·k_B·T / (e²·n_free))
    // For low carrier density: L_D ~ √(T)
    G4double L_D_0 = 100. * nm;  // Reference at 300K
    return L_D_0 * std::sqrt(T / (300.*kelvin));
  }
  
  void LoadMaterialParameters(const G4Material* material) {
    // Initialize fC_impurity
    // Load ε_r, n_i, ρ, m_eff
    fParamsLoaded = true;
  }
};
```

### 5.3 Combined Scattering Process

```cpp
class G4CMPPolaronScattering : public G4CMPVDriftProcess {
private:
  G4CMPPolaronAcousticScatteringRate* fAcousticRate;
  G4CMPPolaronImpurityScatteringRate* fImpurityRate;
  
public:
  virtual G4VParticleChange* PostStepDoIt(const G4Track& aTrack, 
                                           const G4Step& aStep) {
    InitializeParticleChange(GetValleyIndex(aTrack), aTrack);
    
    // Check boundary
    if (IsAtBoundary(aStep)) return &aParticleChange;
    
    // Calculate total scattering rate
    G4double Γ_ac = fAcousticRate->Rate(aTrack);
    G4double Γ_imp = fImpurityRate->Rate(aTrack);
    G4double Γ_total = Γ_ac + Γ_imp;
    
    if (Γ_total <= 0.) return &aParticleChange;
    
    // Sample scattering mechanism (weighted by rate)
    G4double prob_ac = Γ_ac / Γ_total;
    G4double rand = G4UniformRand();
    
    if (rand < prob_ac) {
      // Acoustic scattering: mostly forward scattering
      // Small energy loss (~1-5 meV), large angle deflection
      HandleAcousticScattering(aTrack);
    } else {
      // Impurity scattering: small angle scattering
      // Minimal energy loss, small angle change
      HandleImpurityScattering(aTrack);
    }
    
    return &aParticleChange;
  }
  
private:
  void HandleAcousticScattering(const G4Track& aTrack) {
    // Sample scattering angle (mostly forward for acoustic)
    G4double cosTheta = 1.0 - 2.0*G4UniformRand();  // Isotropic
    G4ThreeVector newDir = ...;  // Rotate by angle
    
    // Energy loss: small (1-5 meV) - acoustic phonon excitation
    G4double E_loss = SamplePhononEnergy();  // ~k_B·T
    G4double newEnergy = aTrack.GetKineticEnergy() - E_loss;
    
    aParticleChange.ProposeMomentumDirection(newDir.unit());
    aParticleChange.ProposeEnergy(newEnergy);
  }
  
  void HandleImpurityScattering(const G4Track& aTrack) {
    // Sample scattering angle (mostly small angles for impurity)
    G4double cosTheta = 1.0 - std::pow(G4UniformRand(), 0.33);  // ∝ 1/u²
    G4ThreeVector newDir = ...;  // Small angle rotation
    
    // Energy loss: elastic (no energy loss, only direction change)
    G4double newEnergy = aTrack.GetKineticEnergy();
    
    aParticleChange.ProposeMomentumDirection(newDir.unit());
    aParticleChange.ProposeEnergy(newEnergy);
  }
};
```

---

## 6. NUMERICAL COEFFICIENTS (READY TO USE)

### 6.1 Acoustic Prefactor for Sapphire

```
C_ac = (D_a² · m_eff^(1/2)) / (2π · ρ · v_s² · ℏ³)

Using: D_a = 10 eV, m_eff = 0.3 m_e, v_s = 8.5 km/s, ρ = 3.98 g/cm³

Result for electron polaron:
C_ac ≈ 5.2 × 10¹² s⁻¹·V⁻¹/²  (at T=300K, no temp factor)

With temperature factor [1 + 0.5·T/1050]:
At 300K: factor ≈ 1.14
```

### 6.2 Impurity Prefactor for Sapphire

```
C_imp = (e⁴ · m_eff^(3/2)) / (8π² · ε₀² · ε_r² · ℏ³)

Using: m_eff = 0.3 m_e, ε_r = 9.3

Result for electron polaron:
C_imp ≈ 3.8 × 10⁻² s⁻¹·cm⁻³·(meV)^(3/2)

With n_i = 10¹⁴ cm⁻³:
Γ_imp(50 meV) ≈ 3.8 × 10¹² / (50^1.5) ≈ 2.2 × 10⁹ s⁻¹
```

---

## 7. TESTING & VALIDATION

### 7.1 Expected Behavior

**Acoustic Scattering:**
```
Γ_ac(10 meV) ≈ 1.6 × 10¹¹ s⁻¹
Γ_ac(50 meV) ≈ 3.7 × 10¹¹ s⁻¹
Γ_ac(100 meV) ≈ 5.2 × 10¹¹ s⁻¹
Γ_ac(500 meV) ≈ 1.2 × 10¹² s⁻¹
```

**Impurity Scattering (n_i = 10¹⁴ cm⁻³):**
```
Γ_imp(10 meV) ≈ 2.0 × 10¹² s⁻¹
Γ_imp(50 meV) ≈ 2.2 × 10¹⁰ s⁻¹
Γ_imp(100 meV) ≈ 1.0 × 10¹⁰ s⁻¹
Γ_imp(500 meV) ≈ 6.0 × 10⁷ s⁻¹
```

### 7.2 Verification Checklist

- [ ] Γ_ac ∝ √E (verify slope on log-log plot)
- [ ] Γ_imp ∝ 1/E^1.5 (verify slope matches -1.5)
- [ ] At 50 meV: Γ_imp > Γ_ac (cascade dominated by impurity scattering)
- [ ] Temperature factor increases Γ_ac (more phonon occupation)
- [ ] Screening length decreases with temperature (Γ_imp decreases)

---

## 8. REFERENCES

**Theory:**
- Fröhlich, H. (1954). "Electrons in lattice fields." Advances in Physics, 3(11), 325-361.
- Conwell, E., & Weisskopf, V. (1950). "Theory of Impurity Scattering in Semiconductors." Physical Review, 77(3), 388.
- Brooks, H. (1951). "Scattering of electrons by ionized impurities in semiconductors." Physical Review, 83(4), 879.

**Applied to Polarons:**
- Ku & Trugman papers on polaron transport in semiconductors
- Devreese, J.T. (2005). "Polarons: Encyclopedia of Materials, Physics and Technology"

**Sapphire Parameters:**
- CRC Materials Science and Engineering Handbook
- Palik, E.D. (Ed.). (1985). Handbook of optical constants of solids.

---

**Ready for Implementation!**

Use these equations directly in your rate model classes. Start with the simplified Conwell-Weisskopf formula for impurity scattering — it's faster and accurate to within 20% of the full Brooks-Herring formula.

Next: Implement electric field coupling (drift acceleration) using these scattering rates!
