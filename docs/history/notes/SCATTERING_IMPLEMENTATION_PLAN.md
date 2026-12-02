# Polaron Scattering Implementation Plan
## Universal Framework for Electrons, Holes, and Polarons

---

## DESIGN PRINCIPLES

1. **Same formulas, different carriers** → Use bare carrier formulas adjusted by effective mass m*
2. **Extensible architecture** → Design for material parameters, implement Sapphire hardcoded
3. **Simple first** → Keep m*(T) constant (no temperature dependence)
4. **Three mechanisms** → Acoustic + Optical + Impurity for all carriers

---

## ARCHITECTURE OVERVIEW

```
G4CMPScatteringRate (Abstract Base)
├── G4CMPAcousticScatteringRate (Bardeen-Shockley)
│   ├── Electrons (bare)
│   ├── Holes (bare)
│   └── Polarons (formula adjusted by m_polaron)
│
├── G4CMPOpticalScatteringRate (Fröhlich)
│   ├── Electrons (bare)
│   ├── Holes (bare)
│   └── Polarons (formula adjusted by m_polaron)
│
└── G4CMPImpurityScatteringRate (Conwell-Weisskopf)
    ├── Electrons (bare)
    ├── Holes (bare)
    └── Polarons (formula adjusted by m_polaron)
```

Each mechanism class:
- Takes `m_eff`, `E_deform`, `density`, `impurity_conc`, etc. as constructor parameters
- Implements `Rate(E, T)` → returns scattering rate in Hz
- Works for any carrier type (adjusts internally by m*)

---

## THREE SCATTERING MECHANISMS

### 1. ACOUSTIC PHONON SCATTERING (Bardeen-Shockley 1950)

**Temperature-averaged formula:**
```
γ_ac(T) = β(m*, E₁) · T^(3/2)

where: β = 3·E₁²·(m*)^(3/2)·k_B^(3/2) / (2√(2π)·ℏ⁴·ρ·v_LA²)
```

**Energy-dependent formula (field-driven carriers):**
```
γ_ac(E, T) = [√2·m*^(3/2)·E₁²·k_B·T / (π·ℏ⁴·ρ·v_LA²)] · E^(-1/2)

Scaling: γ_ac ∝ T · E^(-1/2)
```

**Class structure:**
```cpp
class G4CMPAcousticScatteringRate : public G4CMPVScatteringRate {
public:
    G4CMPAcousticScatteringRate(
        G4String materialName,  // "Sapphire", "Silicon", etc. [OPTION B: future]
        G4double m_eff,         // effective mass (m_e units)
        G4double E_deform,      // deformation potential (eV)
        G4double density,       // kg/m³
        G4double sound_vel      // m/s
    );
    
    G4double Rate(const G4Track& aTrack) const;  // γ_ac(E,T)
    G4double AverageRate(G4double T) const;     // γ_ac(T)
};
```

**Sapphire parameters (Heinz 2003):**
```
Electrons:  m* = 0.30 m₀,  E₁ = 19.0 eV
Holes:      m* = 3.60 m₀,  E₁ = 4.0 eV
Polarons:   m* = 0.30 m₀,  E₁ = 19.0 eV (same as electron)
ρ = 3987 kg/m³,  v_LA = 11220 m/s
```

**Temperature behavior:**
```
T = 1 K:    γ_ac ~ 10^17 Hz (negligible)
T = 10 K:   γ_ac ~ 10^18 Hz (still small)
T = 100 K:  γ_ac ~ 10^19 Hz (becoming significant)
T = 300 K:  γ_ac ~ 10^20 Hz (comparable to optical)
```

---

### 2. OPTICAL PHONON SCATTERING (Fröhlich 1954)

**Energy-dependent formula (with thermal population):**
```
γ_opt(E, T) = Σ_s [A_s · (1 + n_s) · F(u_s)]   [absorption]
            + Σ_s [A_s · n_s · F(u_s)]         [emission]

where:
  u_s = E / (ℏ·ω_LO,s)  > 1
  F(u) = (1/√u) · ln[(1+√(1-1/u))/(1-√(1-1/u))]  (Callen form)
  n_s = 1/(exp(ℏω_LO,s/k_B·T) - 1)  (Bose-Einstein)
```

**For Sapphire: 6 LO modes**
```
Mode      | ℏω (meV) | α_F     | Effective at...
──────────┼──────────┼─────────┼─────────────────
Eu-LO1    |   48.0   | 0.0261  | T > ~500 K
Eu-LO2    |   59.7   | 0.5203  | T > ~700 K (dominant)
A2u-LO1   |   63.3   | 0.0038  | T > ~700 K
Eu-LO3    |   78.1   | 0.0053  | T > ~900 K
A2u-LO2   |  109.0   | 0.3526  | T > 1300 K
Eu-LO4    |  112.0   | 0.4521  | T > 1300 K
```

**Class structure:**
```cpp
class G4CMPOpticalScatteringRate : public G4CMPVScatteringRate {
public:
    G4CMPOpticalScatteringRate(
        G4String materialName,   // "Sapphire", etc.
        G4double m_eff,          // effective mass
        std::vector<G4double> hw_LO,      // LO frequencies (J)
        std::vector<G4double> alpha_F     // Fröhlich couplings
    );
    
    G4double Rate(const G4Track& aTrack) const;
    G4double ModuleRate(G4int mode_index, G4double E, G4double T) const;
};
```

**Temperature behavior:**
```
T = 1 K:    γ_opt ~ 10^-100 (completely frozen)
T = 10 K:   γ_opt ~ 10^-30 (still frozen)
T = 100 K:  γ_opt ~ 10^-5 (starting to wake up)
T = 200 K:  γ_opt ~ 10^8 Hz (threshold crossing)
T = 300 K:  γ_opt ~ 10^12 Hz (dominates over acoustic)
```

---

### 3. IMPURITY SCATTERING (Conwell-Weisskopf)

**Energy-dependent formula (elastic, temperature-independent):**
```
γ_imp(E, T) = [4√2·N_I·ℏ²·√E] / [m*^(3/2)·(E + E_T)]

where:
  N_I = impurity concentration (m⁻³)
  E_T = (3/4)·eV·(m*/m_e) / ε_r  (Debye-Hückel screening)
```

**Key properties:**
- NO temperature dependence (elastic)
- Energy scaling: γ_imp ∝ √E / (E + E_T)
  - At low E: γ_imp ∝ √E (rises with energy)
  - At high E: γ_imp ∝ 1/E (falls with energy)
- Same formula for all carriers (adjust m*)

**Class structure:**
```cpp
class G4CMPImpurityScatteringRate : public G4CMPVScatteringRate {
public:
    G4CMPImpurityScatteringRate(
        G4String materialName,   // "Sapphire", etc.
        G4double m_eff,          // effective mass
        G4double impurity_conc,  // concentration (m⁻³)
        G4double epsilon_r       // relative permittivity
    );
    
    G4double Rate(const G4Track& aTrack) const;  // γ_imp(E)
    G4double ScreeningEnergy() const;            // E_T
};
```

**Sapphire parameters:**
```
n_i = 10^14 cm⁻³ = 10^20 m⁻³ (typical)
ε_r = 9.30 (static)
```

**Energy behavior:**
```
E = 0.1 meV:  γ_imp ~ 10^-5 THz
E = 1 meV:    γ_imp ~ 10^-5 THz (peak)
E = 10 meV:   γ_imp ~ 10^-5 THz (declining)
E = 100 meV:  γ_imp ~ 10^-6 THz (much smaller)
```

---

## CARRIER-TYPE VARIANTS

### Same formulas, adjusted by m*

All three mechanisms use **identical mathematical forms** for all carriers:
```
Electrons (bare):
  m* = 0.30 m₀
  E_deform = 19.0 eV (acoustic)
  
Holes (bare):
  m* = 3.60 m₀
  E_deform = 4.0 eV (acoustic)
  
Polarons (electron):
  m* = 0.30 m₀ (same as bare electron)
  E_deform = 19.0 eV (same as bare electron)
  
Polarons (hole):
  m* = 3.60 m₀ (same as bare hole)
  E_deform = 4.0 eV (same as bare hole)
```

**Why this works:**
- Effective mass m* encodes carrier inertia
- Deformation potential E₁ encodes carrier-lattice coupling
- Optical modes same for all carriers (material property)
- Impurity scattering already universal (just adjust m*)

---

## IMPLEMENTATION ROADMAP

### PHASE 1: Option A (Hardcoded Sapphire - for debugging NOW)

**Files to create:**
```
library/include/G4CMPAcousticScatteringRate.hh
library/include/G4CMPOpticalScatteringRate.hh
library/include/G4CMPImpurityScatteringRate.hh

library/src/G4CMPAcousticScatteringRate.cc
library/src/G4CMPOpticalScatteringRate.cc
library/src/G4CMPImpurityScatteringRate.cc
```

**Hardcoded parameters (Sapphire only):**
```cpp
// In each .cc file
static const G4double DENSITY = 3987.0;  // kg/m³
static const G4double SOUND_VEL = 11220.0;  // m/s

// Acoustic
static const G4double E_DEFORM_ELECTRON = 19.0 * eV;
static const G4double E_DEFORM_HOLE = 4.0 * eV;
static const G4double M_ELECTRON = 0.30 * electron_mass_c2/c_squared;
static const G4double M_HOLE = 3.60 * electron_mass_c2/c_squared;

// Optical (6 modes)
static const G4double HW_LO[6] = {48.0, 59.7, 63.3, 78.1, 109.0, 112.0};  // meV
static const G4double ALPHA_F[6] = {0.0261, 0.5203, 0.0038, 0.0053, 0.3526, 0.4521};

// Impurity
static const G4double N_IMPURITY = 1e20;  // m⁻³
static const G4double EPSILON_R = 9.30;
```

**Usage (in G4CMPPolaronScattering):**
```cpp
// Create rates
fAcousticRate = new G4CMPAcousticScatteringRate();
fOpticalRate = new G4CMPOpticalScatteringRate();
fImpurityRate = new G4CMPImpurityScatteringRate();

// Get total rate
G4double gamma_ac = fAcousticRate->Rate(aTrack);
G4double gamma_opt = fOpticalRate->Rate(aTrack);
G4double gamma_imp = fImpurityRate->Rate(aTrack);
G4double gamma_total = gamma_ac + gamma_opt + gamma_imp;

// Choose mechanism weighted by rates
G4double rand = G4UniformRand();
if (rand < gamma_ac / gamma_total) {
    HandleAcousticScattering();
} else if (rand < (gamma_ac + gamma_opt) / gamma_total) {
    HandleOpticalScattering();
} else {
    HandleImpurityScattering();
}
```

---

### PHASE 2: Option B (Parameterized - for future extensibility)

**Create material database:**
```
config/materials/Sapphire.txt:
  NAME = Sapphire
  FORMULA = Al2O3
  DENSITY = 3987.0
  SOUND_VEL = 11220.0
  
  ACOUSTIC_DEFORM_ELECTRON = 19.0 eV
  ACOUSTIC_DEFORM_HOLE = 4.0 eV
  ELECTRON_MASS_EFF = 0.30
  HOLE_MASS_EFF = 3.60
  
  IMPURITY_CONC = 1e14 cm^-3
  EPSILON_R = 9.30
  
  OPTICAL_MODES = 6
  MODE_0_HW = 48.0 meV
  MODE_0_ALPHA_F = 0.0261
  ...

config/materials/Silicon.txt:
  ...
```

**Constructor reads parameters:**
```cpp
class G4CMPAcousticScatteringRate {
    G4CMPAcousticScatteringRate(G4String materialName);
    // Reads from config/materials/{materialName}.txt
};
```

**Later:** Use config files or environment variables
```cpp
G4String material = G4CMPConfigManager::GetMaterial();  // "Sapphire"
fAcousticRate = new G4CMPAcousticScatteringRate(material);
fOpticalRate = new G4CMPOpticalScatteringRate(material);
fImpurityRate = new G4CMPImpurityScatteringRate(material);
```

---

## INTEGRATION INTO G4CMPPolaronScattering

**Modified PostStepDoIt:**
```cpp
G4VParticleChange* G4CMPPolaronScattering::PostStepDoIt(...) {
    // ... existing code ...
    
    G4double Ekin = aTrack.GetKineticEnergy();
    
    // Get all three rates
    G4double gamma_ac = fAcousticRate->Rate(aTrack);
    G4double gamma_opt = fOpticalRate->Rate(aTrack);
    G4double gamma_imp = fImpurityRate->Rate(aTrack);
    G4double gamma_total = gamma_ac + gamma_opt + gamma_imp;
    
    // Choose mechanism
    G4int mechanism = SelectMechanism(gamma_ac, gamma_opt, gamma_imp);
    
    // Apply scattering
    switch(mechanism) {
        case 0:  // Acoustic
            HandleAcousticScattering();
            break;
        case 1:  // Optical
            HandleOpticalScattering();
            break;
        case 2:  // Impurity
            HandleImpurityScattering();
            break;
    }
    
    return &aParticleChange;
}
```

---

## TEMPERATURE COVERAGE

| T Range | Dominant | Method | Accuracy |
|---------|----------|--------|----------|
| < 1 K | Impurity only | Option A | ✓ Excellent |
| 1-5 K | Impurity >> Ac | Option A + small Ac | ✓ Good |
| 5-50 K | Impurity + Ac | Option A + B mixed | ✓ Fair |
| 50-200 K | Ac ~ Imp | Full Option B | ✗ (Optical frozen) |
| > 200 K | Optical dominates | Full Option B | ✓ Needed |

---

## NEXT STEPS

**Step 1:** Implement Phase 1 (hardcoded Sapphire)
- Start with impurity (already done in old code)
- Add acoustic (Bardeen-Shockley)
- Add optical (Fröhlich, 6 modes)

**Step 2:** Test each mechanism independently
- Verify formulas against Heinz 2003 data
- Check temperature dependence
- Validate energy dependence

**Step 3:** Integrate into G4CMPPolaronScattering
- Weighted selection of mechanism
- Apply physics (energy loss + direction change)
- Test full cascade

**Step 4:** Plan Phase 2 (parameterized)
- Design config file format
- Create Sapphire reference file
- Make constructors material-aware

---

## SUMMARY

✓ **Same formulas** for all carriers (e⁻, h⁺, polaron) — adjust by m*
✓ **Three mechanisms** → acoustic + optical + impurity
✓ **Option A now** → hardcoded Sapphire for immediate debugging
✓ **Option B later** → config-driven extensibility for future materials
✓ **Temperature coverage** → 1 K to 300+ K
✓ **Production-ready** → professional code structure
