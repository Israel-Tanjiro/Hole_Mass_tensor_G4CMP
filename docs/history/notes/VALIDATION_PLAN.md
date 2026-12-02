# Polaron Hopping Transport: Comprehensive Validation Plan

**Objective:** Validate the G4CMPPolaronHoppingTransport implementation against experimental data for small polarons in sapphire (Al₂O₃).

**Primary Reference:** Storchak et al., Phys. Rev. B 56, 55 (1997) - "Quantum transport of electronic polarons in sapphire"

---

## 1. VALIDATION FRAMEWORK

### 1.1 Validation Hierarchy

```
┌─────────────────────────────────────────────────────────┐
│ TIER 1: Physics Validation (Theory vs Simulation)       │
│ - Verify equations implemented correctly               │
│ - Check numerical stability                            │
│ - Validate parameter ranges                            │
└──────────────────┬──────────────────────────────────────┘
                   │
┌──────────────────▼──────────────────────────────────────┐
│ TIER 2: Analytical Validation (Known Solutions)         │
│ - Test against analytical diffusion formulas           │
│ - Compare bottleneck effect predictions                │
│ - Temperature crossover behavior                       │
└──────────────────┬──────────────────────────────────────┘
                   │
┌──────────────────▼──────────────────────────────────────┐
│ TIER 3: Experimental Validation (Literature Data)       │
│ - Muon formation rates (μSR experiments)               │
│ - Temperature dependence curves                        │
│ - Activation energies                                  │
│ - Diffusion coefficients                               │
└──────────────────┬──────────────────────────────────────┘
                   │
┌──────────────────▼──────────────────────────────────────┐
│ TIER 4: Integration Validation (Full Simulation)        │
│ - Track length distributions                           │
│ - Mean free path statistics                            │
│ - Electron-hole comparison                             │
│ - Energy loss per track                                │
└─────────────────────────────────────────────────────────┘
```

---

## 2. TIER 1: PHYSICS VALIDATION

### 2.1 Unit Verification

**Test:** Ensure all constants and derived quantities have correct units.

**Checks:**
```python
# In Python test script
def test_units():
    # Debye temperature: scalar (K)
    assert isinstance(Theta_D, float) and Theta_D > 0
    
    # Diffusion coefficient: velocity × length = m²/s
    D = 1e-21  # m²/s
    assert D > 0
    
    # Mean free path: length = m
    lambda_eff = D / v  # (m²/s) / (m/s) = m ✓
    
    # Energy shift: Joules
    Omega = k_B * Theta_D  # K × J/K = J ✓
    
    # Temperature-dependent factor: dimensionless
    factor = T / Theta_D  # K / K = 1 ✓
```

### 2.2 Limiting Cases

**Test 1: High Temperature Limit**
```
When T >> Theta_D:
- D_2ph should dominate
- D_1ph should be negligible
- D_total ≈ D_2ph (constant)
```

**Implementation Check:**
```cpp
// At T = 5000 K (>> 1042 K):
double D_2ph = DiffusionTwoPhonon(Omega, 5000*kelvin);
double D_1ph = DiffusionOnePhonon(Omega, 5000*kelvin);
double D_total = DiffusionTotal(Omega, 5000*kelvin);

// Verify: D_total ≈ D_2ph
ASSERT_NEAR(D_total / D_2ph, 1.0, 0.1);  // Within 10%
```

**Test 2: Low Temperature Limit**
```
When T << Theta_D/50:
- D_1ph should dominate
- D_2ph should be very small
- D_1ph should be ~constant (T-independent)
```

**Implementation Check:**
```cpp
// At T = 1 K (<< 104 K = Theta_D/10):
double D_1ph_1K = DiffusionOnePhonon(Omega, 1*kelvin);
double D_1ph_2K = DiffusionOnePhonon(Omega, 2*kelvin);

// Verify: weak T-dependence (should be ~constant)
double ratio = D_1ph_2K / D_1ph_1K;
ASSERT_NEAR(ratio, 1.0, 0.2);  // Within 20%
```

**Test 3: Bottleneck Effect**
```
When D_1ph ~ D_2ph (crossover region):
- D_total should be noticeably smaller than either component
- 1/D_total = 1/D_2ph + 1/D_1ph
```

**Implementation Check:**
```cpp
// At T = 50 K (transition region):
double D_2ph = DiffusionTwoPhonon(Omega, 50*kelvin);
double D_1ph = DiffusionOnePhonon(Omega, 50*kelvin);
double D_total = DiffusionTotal(Omega, 50*kelvin);

// Verify harmonic mean formula
double D_harmonic = 1.0 / (1.0/D_2ph + 1.0/D_1ph);
ASSERT_NEAR(D_total / D_harmonic, 1.0, 1e-6);  // Machine precision
```

---

## 3. TIER 2: ANALYTICAL VALIDATION

### 3.1 Python vs C++ Comparison

**Methodology:** 
- Use the Python prototype as reference
- Run identical test cases in both
- Compare numerical results
- Verify agreement to machine precision

**Test Matrix:**
```
Temperature range: [1, 5, 10, 20, 50, 100, 300, 1000] K
Omega values: [E_T/10, E_T, E_T*10]

For each (T, Omega) pair:
- Compute D_2ph(Omega, T) in Python
- Compute D_2ph(Omega, T) in C++
- Verify: |Python - C++| / Python < 1e-10
```

**Acceptance Criteria:**
```
Maximum relative error: < 0.01% (0.01 × 10^-2)
This ensures numerical differences don't obscure physics
```

### 3.2 Temperature Dependence Curve

**Expected Behavior:**

```
Log-log plot: D vs T

Slope characteristics:
- At T < 20 K:   D ∝ T^1 (one-phonon, linear)
- At T > 100 K:  D ∝ T^0 (two-phonon, constant)
- At T ~ 50 K:   Transition region (bottleneck dominates)
```

**Validation Test:**
```python
# Fit D(T) in different regions
T_low = [1, 2, 5, 10, 15, 20]  # K
T_high = [100, 200, 300, 500, 1000]  # K

# Low-T fit: log(D) = a + b*log(T)
# Expected slope b ≈ 1.0

# High-T fit: log(D) = a + b*log(T)  
# Expected slope b ≈ 0.0 (constant, flat)

a_low, b_low = fit_power_law(T_low, D(T_low))
a_high, b_high = fit_power_law(T_high, D(T_high))

assert abs(b_low - 1.0) < 0.1
assert abs(b_high - 0.0) < 0.1
```

---

## 4. TIER 3: EXPERIMENTAL VALIDATION

### 4.1 Experimental Data Sources

**Primary Source: Storchak et al. (1997)**
- Figure 3: Muonium formation rate vs temperature
- Data: T ∈ [1, 150] K
- Observable: μ_F(T) = 1/τ (formation rate)
- Relationship: μ_F ∝ D(r) via Eq. (4) in paper

**Key Measurements:**
```
Temperature (K) | μ_F (10^6 s^-1) | Regime
─────────────────────────────────────────────
5              | ~0.4           | One-phonon (T-ind.)
10             | ~0.4           | One-phonon (T-ind.)
20             | ~0.4           | One-phonon (T-ind.)
40             | ~1.0           | Transition
100            | ~3.0           | Two-phonon (T-dep.)
150            | ~5.0           | Two-phonon
```

### 4.2 Observable Mapping

**From Simulation → Observable**

```
Simulation Output          → Experimental Observable
─────────────────────────────────────────────────────
D(T) [m²/s]              → μ_F(T) [s^-1]
                            via Einstein relation:
                            μ_F = (e/(k_B·T)) × D

λ_eff(T) = D(T)/v        → Mean hopping distance
                            (not directly measured)

T-dependence: T^1 → T^0  → Transition from 
                            one-phonon to two-phonon
```

### 4.3 Quantitative Validation Tests

**Test 1: Formation Rate Temperature Dependence**

```cpp
// Extract formation rate from muonium formation time
// μ_F = 1 / τ_formation (from Eq. 3-4 in paper)

double tau_formation = MuoniumFormationTime(T);
double mu_F = 1.0 / tau_formation;  // Formation rate [1/s]

// Compare with experimental curve (Fig. 3, Storchak 1997)
// Expected behavior:
// - Below 20 K: μ_F ~ constant (~0.4×10^6 s^-1)
// - Above 100 K: μ_F ~ linear with T

double expected_low_T = 0.4e6;  // s^-1 at T < 20 K
double expected_slope = /* extract from Fig. 3 */;

ASSERT_NEAR(mu_F(5K) / expected_low_T, 1.0, 0.2);  // ±20%
```

**Test 2: Crossover Temperature**

```
From paper: 
- One-phonon region: T < 20 K
- Transition region: 20 K < T < 100 K  
- Two-phonon region: T > 100 K

Verify simulation shows same crossover:
- At T = 10 K:  D_1ph >> D_2ph
- At T = 50 K:  D_1ph ~ D_2ph (bottleneck)
- At T = 150 K: D_2ph >> D_1ph
```

**Implementation:**
```cpp
struct CrossoverValidation {
    double T_low = 10*kelvin;
    double T_mid = 50*kelvin;
    double T_high = 150*kelvin;
    
    // Calculate ratios
    double ratio_low = DiffusionOnePhonon(Omega, T_low) / 
                       DiffusionTwoPhonon(Omega, T_low);
    double ratio_mid = DiffusionOnePhonon(Omega, T_mid) / 
                       DiffusionTwoPhonon(Omega, T_mid);
    double ratio_high = DiffusionOnePhonon(Omega, T_high) / 
                        DiffusionTwoPhonon(Omega, T_high);
    
    // Verify:
    // ratio_low >> 1   (one-phonon dominates)
    // ratio_mid ~ 1    (both comparable)
    // ratio_high << 1  (two-phonon dominates)
    
    assert(ratio_low > 10.0);
    assert(0.1 < ratio_mid && ratio_mid < 10.0);
    assert(ratio_high < 0.1);
};
```

**Test 3: Activation Energy vs Paper**

From paper: Activation energy ≈ 130-170 K
- This is the "effective" activation energy in the transition region
- Extract from simulation: slope of ln(μ_F) vs 1/T

```python
def extract_activation_energy(T_array, mu_F_array):
    """Extract activation energy from Arrhenius plot"""
    log_mu_F = np.log(mu_F_array)
    inv_T = 1.0 / T_array
    
    slope = np.polyfit(inv_T, log_mu_F, 1)[0]
    E_a = slope * k_B  # Convert to energy
    
    return E_a / eV  # in eV or K
```

**Expected Result:**
```
Simulation E_a should be: 130-200 K
Literature E_a: 130-170 K
Tolerance: ±30%
```

---

## 5. TIER 4: INTEGRATION VALIDATION

### 5.1 Full Simulation Test Cases

**Test Case 1: Electron vs Hole Transport**

```cpp
// Create identical polarons except for charge type
G4ParticleDefinition* electron_polaron = /* electron type */;
G4ParticleDefinition* hole_polaron = /* hole type */;

for (double T : {1, 10, 50, 100} K) {
    // Electron: use scattering mechanism
    double lambda_e = ScatteringProcess->GetMeanFreePath(e_track, T);
    
    // Hole: use hopping mechanism
    double lambda_h = HoppingProcess->GetMeanFreePath(h_track, T);
    
    // Compare
    // Expected: lambda_e >> lambda_h (hopping more localized)
    assert(lambda_h < lambda_e);
}
```

**Test Case 2: Step Statistics**

```
Track 1000 polarons each for 1 μm distance

Measurements:
├─ Number of steps
├─ Step length distribution
├─ Mean step length
├─ Energy loss per step
└─ Scattering angle distribution

Compare:
- Hopping (new): Small steps (~angstrom), many steps
- Scattering (existing): Larger steps (~mm), few steps
```

**Implementation:**
```cpp
struct TrackStatistics {
    int num_steps = 0;
    double total_distance = 0;
    std::vector<double> step_lengths;
    std::vector<double> energy_loss;
    
    void Analyze() {
        double mean_step = total_distance / num_steps;
        double std_dev = /* compute */;
        
        // Expected for hopping:
        // mean_step ~ 1e-10 m (angstrom)
        // num_steps >> 1000 (very many)
        
        // Expected for scattering:
        // mean_step ~ 1e-5 m (micrometers)
        // num_steps ~ 10-100
    }
};
```

### 5.2 Comparison Metrics

**Metric 1: Mean Free Path Ratio**

```
λ_hopping / λ_scattering @ same (E, T)

Expected:
- At 1 K: ratio ~ 10^-15 (hopping much more localized)
- At 300 K: ratio ~ 10^-10 (still much smaller)

This shows hopping is fundamentally different transport mechanism
```

**Metric 2: Temperature Sensitivity**

```
d(λ) / dT at constant E

Scattering: λ decreases with T (more collisions)
Hopping: λ increases with T (easier tunneling)

Sign of slope should be OPPOSITE for validation
```

**Metric 3: Effective Activation Energy**

```
Extract from: ln(λ) vs 1/T in transition region

Compare with paper's extraction from μSR data
Expected range: 100-200 K
```

---

## 6. VALIDATION ACCEPTANCE CRITERIA

### 6.1 Physics-Level Acceptance

| Criterion | Target | Tolerance | Status |
|-----------|--------|-----------|--------|
| Unit consistency | Pass | — | TBD |
| High-T limit (D_2ph) | D ∝ T^0 | Slope ∈ [-0.1, 0.1] | TBD |
| Low-T limit (D_1ph) | D ∝ T^1 | Slope ∈ [0.9, 1.1] | TBD |
| Bottleneck behavior | Harmonic mean | <1% error | TBD |
| Crossover point | 20-100 K | ±50% allowed | TBD |

### 6.2 Experimental-Level Acceptance

| Criterion | Target | Tolerance | Status |
|-----------|--------|-----------|--------|
| Low-T formation rate | 0.4×10^6 s^-1 | ±20% | TBD |
| High-T slope | Figure 3 | ±30% | TBD |
| Activation energy | 130-170 K | ±30% | TBD |
| Crossover temperature | 20-100 K | ±50% | TBD |
| Temperature dependence | Fig. 3 overall shape | Visual agreement | TBD |

### 6.3 Integration-Level Acceptance

| Criterion | Target | Tolerance | Status |
|-----------|--------|-----------|--------|
| Mean step length ratio | 10^-15 at 1K | Factor of 3 | TBD |
| T-dependence sign | Opposite to scattering | Confirmed | TBD |
| Total track distance | 1000 μm ±1% | 1% error | TBD |

---

## 7. VALIDATION WORKFLOW

### 7.1 Step-by-Step Execution

```
Week 1: TIER 1 Physics Validation
├─ Implement unit tests for all functions
├─ Test limiting cases (high T, low T, bottleneck)
└─ Fix any numerical issues

Week 2: TIER 2 Analytical Validation
├─ Run Python vs C++ comparison
├─ Plot D(T) curves from simulation
├─ Compare slopes with theory
└─ Validate against known solutions

Week 3: TIER 3 Experimental Validation
├─ Extract formation rates from simulation
├─ Create Arrhenius plot
├─ Compare with Storchak Fig. 3
├─ Extract activation energy
└─ Assess agreement within tolerances

Week 4: TIER 4 Integration Validation
├─ Run full simulations (electrons vs holes)
├─ Collect track statistics
├─ Compare step distributions
├─ Generate comparison plots
└─ Final acceptance/rejection decision
```

### 7.2 Documentation During Validation

For each test, document:

```
TEST: [Name]
─────────────────────────────────────
Purpose: Why this test matters

Setup: Initial conditions

Expected: Theoretical prediction

Result: What we actually got

Analysis: Did it pass? By how much?

Reference: Literature/theory support
```

---

## 8. VALIDATION PLOTS TO GENERATE

1. **Diffusion Coefficient vs Temperature**
   - Overlay: Python, C++, Experimental data
   
2. **Formation Rate vs Temperature**
   - Overlay: Simulation, Storchak Fig. 3
   
3. **Arrhenius Plot: ln(μ_F) vs 1/T**
   - Extract activation energy
   
4. **Step Statistics Distribution**
   - Hopping vs Scattering side-by-side
   
5. **Mean Free Path vs Temperature**
   - Both mechanisms compared
   
6. **Bottleneck Effect**
   - D_1ph, D_2ph, D_total on same plot
   
7. **Electron vs Hole Transport**
   - Track length distributions compared

---

## 9. REFERENCES AND DATA SOURCES

**Primary:**
- Storchak et al., Phys. Rev. B 56, 55 (1997)
  - Figure 3: Muonium formation rate vs T
  - Equation (6-7): Diffusion formulas
  - Table: Parameters

**Secondary:**
- Holstein, T., Ann. Phys. (N.Y.) 8, 343 (1959)
  - Small polaron theory foundations
  
- Kagan & Prokof'ev, in Quantum Tunneling (1992)
  - Quantum diffusion mechanisms
  
- Flynn & Stoneham, Phys. Rev. B 1, 3966 (1970)
  - Polaron transport general theory

---

## 10. SIGN-OFF

**Validation Status:** PENDING

```
Prepared by: [User]
Date: [Date]
Target completion: [Date + 4 weeks]

Approval checkpoints:
☐ TIER 1: Physics Validation PASSED
☐ TIER 2: Analytical Validation PASSED
☐ TIER 3: Experimental Validation PASSED
☐ TIER 4: Integration Validation PASSED
☐ All acceptance criteria met
☐ Ready for production use
```

---

**Next Step:** Run TIER 1 validation tests on the C++ implementation.
