# G4CMP Polaron Formation Integration Guide

## Overview

This guide explains how to integrate the polaron formation implementation into your existing G4CMP simulation framework. The implementation consists of:

1. **G4CMPPolaronFormation** - The main process class
2. **G4CMPScatteringRateInterface** - Three universal scattering rate classes
3. **G4LatticeLogical modifications** - Store polaron parameters
4. **Physics list registration** - Add process to carriers

---

## Architecture Overview

```
G4CMPPolaronFormation (G4VDiscreteProcess)
├─ Triggered when: electron or hole is created
├─ Action 1: UpdateCarrierMass()
│  └─ Multiplies mass by (1 + α/6)
├─ Action 2: EmitPolaronPhonons()
│  └─ Emits ~1.0 eV in LO phonons
└─ Action 3: Updates kinetic energy
   └─ Reduces by formation energy

Scattering Rates (called by transport processes)
├─ G4CMPAcousticScatteringRate
│  └─ γ ∝ (m*)^(3/2) · √E · T
├─ G4CMPOpticalScatteringRate
│  └─ γ ∝ α_F · F(u) · (1 + n_B)
└─ G4CMPImpurityScatteringRate
   └─ γ ∝ √(m*) / E
```

---

## File Integration Steps

### Step 1: Copy Header Files

```bash
cp G4CMPPolaronFormation.hh           $G4CMP/library/include/
cp G4CMPScatteringRateInterface.hh    $G4CMP/library/include/
```

### Step 2: Copy Implementation Files

```bash
cp G4CMPPolaronFormation.cc           $G4CMP/library/src/
cp G4CMPScatteringRateInterface.cc    $G4CMP/library/src/
```

### Step 3: Update G4LatticeLogical

Add these methods to `G4LatticeLogical.hh`:

```cpp
// Polaron parameters
void SetElectronMassFactor(G4double factor) { fElectronMassFactor = factor; }
void SetHoleMassFactor(G4double factor) { fHoleMassFactor = factor; }
void SetPolaronFormationEnergy(G4double eV) { fPolaronFormationEnergy = eV; }
void SetFrohlichCoupling(G4double alpha) { fAlpha = alpha; }

G4double GetElectronMassFactor() const { return fElectronMassFactor; }
G4double GetHoleMassFactor() const { return fHoleMassFactor; }
G4double GetPolaronFormationEnergy() const { return fPolaronFormationEnergy; }
G4double GetFrohlichCoupling() const { return fAlpha; }
```

Add to `G4LatticeLogical.cc` constructor:

```cpp
fElectronMassFactor = 1.0;      // No enhancement by default
fHoleMassFactor = 1.0;
fPolaronFormationEnergy = 1.0 * eV;  // 1 eV default
fAlpha = 1.2;                   // Fröhlich coupling (debug value)
```

### Step 4: Update Physics List

In your physics list (e.g., `YourPhysicsList.cc`):

```cpp
#include "G4CMPPolaronFormation.hh"
#include "G4CMPScatteringRateInterface.hh"

void YourPhysicsList::ConstructProcess() {
  // ... existing processes ...

  // Add polaron formation to all volumes
  G4CMPPolaronFormation* polaronProcess = new G4CMPPolaronFormation();
  polaronProcess->SetVerboseLevel(1);  // Set to 0 for quiet mode
  
  // Register for electrons
  GetProcessManager(G4CMPDriftElectron::Definition())
    ->AddDiscreteProcess(polaronProcess);
  
  // Register for holes
  GetProcessManager(G4CMPDriftHole::Definition())
    ->AddDiscreteProcess(polaronProcess);
}
```

---

## Usage: Configuring Parameters

### Via Python/C++ Before Simulation

```cpp
// Get the lattice
G4LatticeLogical* lattice = /* your lattice */;

// Configure polaron parameters
lattice->SetFrohlichCoupling(1.2);              // α = 1.2
lattice->SetPolaronFormationEnergy(1.0 * eV);   // ΔE_f = 1.0 eV
lattice->SetElectronMassFactor(1.2);            // m_e* = 1.2 × m_bare
lattice->SetHoleMassFactor(1.2);                // m_h* = 1.2 × m_bare
```

### At Runtime (Debug)

When `SetVerboseLevel(1)` is enabled, you'll see:

```
=== G4CMPPolaronFormation Initialized ===
  Formation Energy (ΔE_f): 1 eV
  Mass Enhancement (e-): (1 + 1.2/6) = 1.2
  Mass Enhancement (h+): (1 + 1.2/6) = 1.2
=======================================

Polaron formation: Electron at E_kin = 0.15 eV
  Formation energy emitted: 1 eV
  Phonons emitted: 16
  Energy loss: 1 eV
```

---

## Scattering Rate Usage

### Creating Scattering Rate Objects

```cpp
#include "G4CMPScatteringRateInterface.hh"

// Acoustic scattering
G4CMPAcousticScatteringRate* acoustic = new G4CMPAcousticScatteringRate();

// Optical scattering
G4CMPOpticalScatteringRate* optical = new G4CMPOpticalScatteringRate();

// Impurity scattering (with 1e15 cm^-3 impurity concentration)
G4CMPImpurityScatteringRate* impurity = 
  new G4CMPImpurityScatteringRate(1.0e15 * 1e6 * m / 1e2);  // Convert cm^-3 to m^-3
```

### Computing Scattering Rates

```cpp
G4double energy_eV = 0.15;      // 150 meV
G4double temperature_K = 300.0; // Room temperature
auto particle = G4CMPDriftElectron::Definition();

// Bare electron
G4double gamma_bare = acoustic->GetScatteringRate(energy_eV, temperature_K, particle, false);

// Polaron (enhanced mass)
G4double gamma_polaron = acoustic->GetScatteringRate(energy_eV, temperature_K, particle, true);

G4cout << "Bare electron: " << gamma_bare / (1/ps) << " ps^-1" << G4endl;
G4cout << "Polaron:       " << gamma_polaron / (1/ps) << " ps^-1" << G4endl;
G4cout << "Ratio:         " << gamma_polaron / gamma_bare << G4endl;
```

### Total Scattering Rate (Matthiessen's Law)

```cpp
G4double gamma_total_bare = 
  acoustic->GetScatteringRate(energy_eV, temperature_K, particle, false) +
  optical->GetScatteringRate(energy_eV, temperature_K, particle, false) +
  impurity->GetScatteringRate(energy_eV, temperature_K, particle, false);

G4double gamma_total_polaron = 
  acoustic->GetScatteringRate(energy_eV, temperature_K, particle, true) +
  optical->GetScatteringRate(energy_eV, temperature_K, particle, true) +
  impurity->GetScatteringRate(energy_eV, temperature_K, particle, true);
```

---

## Validation Checklist

Before running full simulations, verify:

- [ ] All header files are in `include/`
- [ ] All `.cc` files are in `src/`
- [ ] G4LatticeLogical has new methods compiled
- [ ] Physics list compiles with new process
- [ ] Verbose output shows polaron formation events
- [ ] Scattering rates increase by expected factors:
  - Acoustic: ×1.32 (factor of 1.2^1.5)
  - Optical: ×1.0 (unchanged)
  - Impurity: ×1.10 (factor of √1.2)

---

## Test Case: Single Electron Polaron Formation

This simple test checks that polaron formation works:

```cpp
// Create a 150 meV electron at origin
G4PrimaryParticle* primaryParticle = 
  new G4PrimaryParticle(G4CMPDriftElectron::Definition(), 0, 0, 0);
primaryParticle->SetKineticEnergy(0.15 * eV);

G4PrimaryVertex* primaryVertex = new G4PrimaryVertex(0, 0, 0, 0);
primaryVertex->AddParticle(primaryParticle);
event->AddPrimaryVertex(primaryVertex);

// Run event
// Expected output:
// - Electron created with 150 meV
// - Polaron formation triggered
// - ~1.0 eV emitted as LO phonons
// - Electron mass enhanced by 1.2×
// - Reduced velocity in subsequent transport
```

---

## Troubleshooting

### Issue: No polaron formation events
**Cause**: Process not registered in physics list
**Fix**: Check `ConstructProcess()` in your physics list

### Issue: Compilation error: "undefined reference to G4CMPPolaronFormation"
**Cause**: `.cc` file not in compile list
**Fix**: Add to your `GNUmakefile` or `CMakeLists.txt`

### Issue: Scattering rates are NaN
**Cause**: Invalid parameters (negative mass, temperature = 0, etc.)
**Fix**: Check input validation in rate calculations

### Issue: Too many phonons emitted
**Cause**: Formation energy larger than carrier kinetic energy
**Fix**: This is physically correct! Phonon emission can exceed carrier E in weak coupling regime

---

## Next Steps

### 1. Integrate Transport Processes
Connect the scattering rates to existing G4CMP transport processes:
- G4CMPDriftElectronProcess
- G4CMPDriftHoleProcess

Modify their `GetMeanFreePath()` to use:
```cpp
G4double gamma = acousticRate->GetScatteringRate(E, T, particle, 
                                                  isCarrierPolaron);
G4double mfp = v / gamma;  // mean free path = velocity / scattering rate
```

### 2. Add Phonon Tracking
Complete the `EmitPolaronPhonons()` method to generate actual phonon tracks using existing G4CMPLOPhononEmission code.

### 3. Run Benchmark Comparisons
Execute simulations comparing:
- Bare carrier transport
- Polaron carrier transport
- Temperature dependence of mobility

### 4. Validate Against Experimental Data
Compare simulation results against:
- Shan et al. (2003) - conductivity measurements
- Storchak et al. (1997) - muon data
- Your own detector measurements

---

## References

**Code Files**:
- `G4CMPPolaronFormation.hh/cc` - Main formation process
- `G4CMPScatteringRateInterface.hh/cc` - Scattering rates
- `SCATTERING_RATE_COMPARISON.md` - Physics comparison

**Key Physics Papers**:
1. Landau-Pekar theory - Polaron formation energy
2. Fröhlich interaction - Electron-phonon coupling
3. Bardeen-Shockley - Acoustic scattering
4. Transport theory - Matthiessen's law

