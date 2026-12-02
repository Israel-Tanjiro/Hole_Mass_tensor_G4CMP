# Polaron Generation from Phonon Downconversion
## Implementation Guide

---

## Overview

This module implements **polaron pair generation** from phonon downconversion in G4CMP, following the architecture of the liquid helium implementation as a template.

**Physics Model:**
- When a phonon reaches the **optical threshold energy** (~25 THz for Sapphire), it can generate an electron-hole polaron pair
- The module generates both an **electron polaron** (m = 0.3 m_e, q = -1) and a **hole polaron** (m = 3.6 m_e, q = +1)
- Momentum distributions are **isotropic**
- Energy can be conserved via **three selectable modes** (tunable based on your physics)
- A tunable **power-law rate formula** gates when generation occurs

---

## Architecture

The implementation mirrors the liquid helium downconversion structure:

### 1. **G4CMPPolaronGenerationRate** 
Rate calculation based on phonon energy.

**File:** `G4CMPPolaronGenerationRate.cc` (header: `.hh`)

**Physics:**
```
Γ(E) = A × (E - E_threshold)^α    for E ≥ E_threshold
Γ(E) = 0                           otherwise
```

**Parameters:**
- `fOpticalFrequency`: Optical phonon frequency (default: 25 THz for Sapphire, tunable)
- `fEnergyThreshold`: E_th = ℏ × 2π × f_opt (computed automatically)
- `fRatePrefactor`: A (default: 1.0e10 Hz, tunable)
- `fRateExponent`: α (default: 1.5, tunable)

**Key Methods:**
```cpp
// Setters (for runtime tuning)
SetOpticalFrequency(G4double freq)
SetRatePrefactor(G4double A)
SetRateExponent(G4double alpha)
SetEnergyThreshold(G4double E_th)

// Getters
GetOpticalFrequency()
GetEnergyThreshold()
GetRatePrefactor()
GetRateExponent()
```

---

### 2. **G4CMPPolaronGeneration**
Kinematics: electron-hole pair generation with energy/momentum conservation.

**File:** `G4CMPPolaronGeneration.cc` (header: `.hh`)

**Physics:**
- Generates two secondary tracks (electron polaron + hole polaron)
- Momentum directions: **isotropic** (random directions on unit sphere)
- Energy distribution: **flexible** (three modes selectable)
- Logging: all events to `PolaronGenerationLog.txt`
- Conservation checks: energy/momentum sanity checks with warnings

**Energy Conservation Modes:**

Three options implemented; set via `SetEnergyConservationMode(mode)`:

| Mode | Formula | Use Case |
|------|---------|----------|
| `MODE_FULL_ABSORPTION` | E_e = E_h = E_phonon / 2 | Simple symmetric split |
| `MODE_MASS_WEIGHTED` | E split by m_h / m_e ratio | Physics-motivated (12:1 ratio) |
| `MODE_THRESHOLD_PLUS_EXCESS` | Each gets E_threshold + excess/2 | Threshold-based generation |

**Key Methods:**
```cpp
// Main entry point (called by Geant4 process)
void DoGeneration(const G4Track& aTrack, const G4Step& step,
                  G4ParticleChange& aParticleChange)

// Set energy conservation mode
SetEnergyConservationMode(EnergyConservationMode mode)

// Get current mode
GetEnergyConservationMode()
```

**Output:**
- Logs to `PolaronGenerationLog.txt` with:
  - Parent phonon energy/direction
  - Electron polaron energy/direction/angles
  - Hole polaron energy/direction/angles
  - Conservation law checks
  - Event counters

---

### 3. **G4PhononPolaronGeneration**
Geant4 process wrapper (standard framework integration).

**File:** `G4PhononPolaronGeneration.cc` (header: `.hh`)

**Role:**
- Inherits from `G4VPhononProcess`
- `PostStepDoIt()`: dispatches to `G4CMPPolaronGeneration::DoGeneration()`
- Uses rate model `G4CMPPolaronGenerationRate`
- Boundary checks (no firing at geometry boundaries)
- Type checking and verbose output

---

## Integration Steps

### 1. **Copy Files**
Copy the six files to your G4CMP source tree:
```
library/include/
  ├─ G4CMPPolaronGenerationRate.hh
  ├─ G4CMPPolaronGeneration.hh
  └─ G4PhononPolaronGeneration.hh

library/src/
  ├─ G4CMPPolaronGenerationRate.cc
  ├─ G4CMPPolaronGeneration.cc
  └─ G4PhononPolaronGeneration.cc
```

### 2. **Update CMakeLists.txt**
Add to your build system:
```cmake
set(sources
    # ... existing sources ...
    src/G4CMPPolaronGenerationRate.cc
    src/G4CMPPolaronGeneration.cc
    src/G4PhononPolaronGeneration.cc
)

set(headers
    # ... existing headers ...
    include/G4CMPPolaronGenerationRate.hh
    include/G4CMPPolaronGeneration.hh
    include/G4PhononPolaronGeneration.hh
)
```

### 3. **Compile**
```bash
mkdir build && cd build
cmake ..
make -j$(nproc)
```

### 4. **Create Polaron Particles in Your Setup**
In your physics setup (typically in a physics list or initialization), register the process:

```cpp
#include "G4PhononPolaronGeneration.hh"

// In your physics list or process registration:
G4PhononPolaronGeneration* polaronGen = new G4PhononPolaronGeneration();

// Register it with the process manager
G4ProcessManager* pManager = particle->GetProcessManager();
pManager->AddDiscreteProcess(polaronGen);
```

### 5. **Optional: Configure Parameters**
In your simulation setup code, tune the rate parameters:

```cpp
// Access the rate model
G4VPhononRateModel* rateModel = polaronGen->GetModel();
auto* polaronRate = dynamic_cast<G4CMPPolaronGenerationRate*>(rateModel);

if (polaronRate) {
    // For a different material with different optical frequency
    polaronRate->SetOpticalFrequency(20.0e12 * hertz);  // 20 THz
    
    // Tune the rate prefactor (A)
    polaronRate->SetRatePrefactor(5.0e9 * hertz);
    
    // Tune the exponent (α)
    polaronRate->SetRateExponent(2.0);
}

// Set energy conservation mode
G4CMPPolaronGeneration::SetEnergyConservationMode(
    G4CMPPolaronGeneration::MODE_MASS_WEIGHTED
);
```

---

## Usage & Tuning Guide

### **Quick Start**
The implementation uses sensible defaults:
- Optical frequency: 25 THz (Sapphire)
- Rate prefactor A: 1.0e10 Hz
- Exponent α: 1.5
- Energy mode: `MODE_FULL_ABSORPTION` (equal split)
- Momentum: isotropic

**No configuration needed to run.**

### **Tuning for Your Material**

1. **Set optical frequency** (material-dependent):
   ```cpp
   polaronRate->SetOpticalFrequency(25.0e12 * hertz);  // Sapphire
   polaronRate->SetOpticalFrequency(20.0e12 * hertz);  // Different material
   ```

2. **Adjust rate prefactor A** to match expected generation rates:
   - Larger A → faster generation
   - Smaller A → slower generation
   ```cpp
   polaronRate->SetRatePrefactor(1.0e10 * hertz);
   ```

3. **Adjust exponent α** for energy dependence:
   - α ≈ 1.0 → linear in excess energy
   - α ≈ 1.5 → √(E_excess) dependence (default)
   - α ≈ 2.0 → quadratic dependence
   ```cpp
   polaronRate->SetRateExponent(1.5);
   ```

4. **Choose energy conservation mode** based on physics:
   ```cpp
   // Equal split (simplest)
   G4CMPPolaronGeneration::SetEnergyConservationMode(
       G4CMPPolaronGeneration::MODE_FULL_ABSORPTION);

   // Physics-motivated by masses
   G4CMPPolaronGeneration::SetEnergyConservationMode(
       G4CMPPolaronGeneration::MODE_MASS_WEIGHTED);

   // Threshold-based (each polaron gets minimum + excess)
   G4CMPPolaronGeneration::SetEnergyConservationMode(
       G4CMPPolaronGeneration::MODE_THRESHOLD_PLUS_EXCESS);
   ```

---

## Output & Diagnostics

### **Log File: `PolaronGenerationLog.txt`**

Each event logs:
```
──────────────────────────────────────────
Event #1
──────────────────────────────────────────

[PARENT PHONON]
  Energy:        1.000000e-20 eV
  Direction:     (0.5, 0.3, 0.8)

[ELECTRON POLARON (m=0.3 m_e, q=-1)]
  Energy:        5.000000e-21 eV
  Direction:     (0.2, 0.8, 0.4)
  Theta:         45.0000 degrees
  Phi:           120.0000 degrees

[HOLE POLARON (m=3.6 m_e, q=+1)]
  Energy:        5.000000e-21 eV
  Direction:     (0.9, -0.1, 0.3)
  Theta:         72.5000 degrees
  Phi:           350.0000 degrees

[CONSERVATION LAWS]
  Parent energy:          1.000000 eV
  Total daughter energy:  1.000000 eV
  Energy difference:      0.000000 eV
  Relative error:         0.000000 %
  Angle between polarons: 85.3000 degrees
```

### **Monitoring**
Enable verbose output:
```cpp
G4PhononPolaronGeneration* polaronGen = new G4PhononPolaronGeneration();
polaronGen->SetVerboseLevel(1);  // Prints to G4cout when events fire
```

---

## Physics Notes for Later Development

### **Phase 2: Velocity Tuning**
Currently, polarons are created with isotropic momentum but no specific velocity model.
To add velocity tuning:
1. Modify `ComputeEnergyDistribution()` to include velocity-dependent factors
2. Use the polaron masses (0.3 m_e and 3.6 m_e) in kinetic energy → momentum conversion
3. Implement small/large polaron regimes if needed

### **Phase 3: Refined Rate Formula**
Currently using simple power-law. To incorporate material-specific physics:
1. Add temperature dependence (if T > 0)
2. Add band structure effects
3. Reference papers and add detailed comments

### **Phase 4: Phonon Emission from Polarons**
After generation, polarons should emit lower-energy phonons to relax.
This will be a separate process module.

---

## References & Comparison to Liquid Helium

| Aspect | He-II Phonons | Polaron Generation |
|--------|---------------|-------------------|
| **Parent** | 1 phonon | 1 phonon |
| **Daughters** | 2 phonons (L+L) | 2 polarons (e-h) |
| **Rate Formula** | Adamenko et al. (complex) | Simple power-law (MVP) |
| **Dispersion** | Non-linear ε(p) | Linear (later: tunable) |
| **Temperature** | T-dependent | T-independent (MVP) |
| **Energy Mode** | Fixed (momentum conservation) | Flexible (3 modes) |

The structure is identical; only the physics is replaced.

---

## Troubleshooting

### **No polarons generated?**
1. Check if phonons reach threshold energy (E > 25 THz for Sapphire)
2. Verify process is registered with particle manager
3. Enable verbose output: `SetVerboseLevel(1)`
4. Check `PolaronGenerationLog.txt` for events

### **Too many/few polarons?**
1. Adjust `fRatePrefactor` (A) up or down
2. Adjust `fRateExponent` (α) for energy dependence

### **Energy not conserved?**
1. Check logs for warnings (rel_error > 1e-6)
2. This is typically due to rounding; non-critical if error < 1%

### **Compilation errors?**
1. Ensure G4CMP headers are in include path
2. Link against G4CMP libraries
3. Check for conflicting header definitions

---

## Quick Reference: Key Classes

```cpp
// Rate model
G4CMPPolaronGenerationRate::SetOpticalFrequency(freq);
G4CMPPolaronGenerationRate::SetRatePrefactor(A);
G4CMPPolaronGenerationRate::SetRateExponent(alpha);

// Kinematics
G4CMPPolaronGeneration::SetEnergyConservationMode(mode);

// Process
G4PhononPolaronGeneration* process = new G4PhononPolaronGeneration();
process->SetVerboseLevel(level);

// Polaron definitions (already in your code)
G4CMPDriftElectronPolaron::Definition()  // m=0.3 m_e, q=-1
G4CMPDriftHolePolaron::Definition()      // m=3.6 m_e, q=+1
```

---

## Next Steps

1. **Integrate** the three modules into your G4CMP build
2. **Test** with a simple phonon source (verify logs look reasonable)
3. **Tune** rate parameters to match expected generation rates
4. **Choose energy mode** based on comparison with your physics expectations
5. **Phase 2:** Add polaron velocity/transport models
6. **Phase 3:** Add phonon emission from relaxing polarons

Good luck! 🚀
