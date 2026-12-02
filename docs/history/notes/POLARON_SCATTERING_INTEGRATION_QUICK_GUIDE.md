# Polaron Scattering Integration — Quick Reference

**Status:** Implementation skeleton complete and ready to integrate  
**Files Created:**
- `G4CMPPolaronScatteringRate.hh` / `.cc` — Rate model (acoustic + impurity)
- `G4CMPPolaronScattering.hh` / `.cc` — Scattering process
- This guide

---

## IMPLEMENTATION SUMMARY

### Rate Model: `G4CMPPolaronScatteringRate`

**What it does:**
- Calculates acoustic scattering rate: `Γ_ac ∝ √E`
- Calculates impurity scattering rate: `Γ_imp ∝ 1/E^(3/2)`
- Combines via Mathiessen's rule: `Γ_total = Γ_ac + Γ_imp`
- Provides mechanism selection (weighted by rates)

**Key methods:**
```cpp
G4double AcousticRate(G4double Ekin);      // Returns Γ_ac in Hz
G4double ImpurityRate(G4double Ekin);      // Returns Γ_imp in Hz
G4double Rate(const G4Track& aTrack);      // Returns Γ_total in Hz
G4int ChooseScatteringMechanism(G4double Ekin);  // Returns 0 (acoustic) or 1 (impurity)
```

**Parameters (hardcoded at T=300K):**
- Electron polaron: `A_ac = 1.5e11`, `A_imp = 2.5e11`
- Hole polaron: `A_ac = 5.2e11`, `A_imp = 9.5e12`
- Debye temperature: 1050 K

---

### Scattering Process: `G4CMPPolaronScattering`

**What it does:**
- Discrete process triggered at each step for polarons
- Selects scattering mechanism (acoustic vs impurity)
- Updates carrier direction and energy

**Key methods:**
```cpp
G4bool IsApplicable(const G4ParticleDefinition& aPD);  // Only polarons
G4VParticleChange* PostStepDoIt(const G4Track& aTrack, const G4Step& aStep);
```

**Acoustic scattering:**
- Energy loss: **1 meV per event** (fixed)
- Direction: **Isotropic** (cos θ = 2u - 1)

**Impurity scattering:**
- Energy loss: **0** (elastic)
- Direction: **Isotropic** (can be refined to peaked-forward later)

---

## INTEGRATION INTO G4CMPPhysics.cc

### Step 1: Add includes (at top of ConstructProcess())

```cpp
#include "G4CMPPolaronScattering.hh"
#include "G4CMPPolaronScatteringRate.hh"
```

### Step 2: Create process instances (in ConstructProcess())

```cpp
G4VProcess* polaronScattering = new G4CMPPolaronScattering();
polaronScattering->SetVerboseLevel(verboseLevel);
```

### Step 3: Register to polaron particles

```cpp
// Electron polaron
G4ParticleDefinition* epDrift = G4CMPDriftElectronPolaron::Definition();
AddG4CMPProcess(polaronScattering, epDrift);

// Hole polaron
G4ParticleDefinition* hpDrift = G4CMPDriftHolePolaron::Definition();
AddG4CMPProcess(polaronScattering, hpDrift);
```

### Complete code snippet:

```cpp
void G4CMPPhysics::ConstructProcess() {
  // ... existing code ...

  // Create polaron scattering process
  G4VProcess* polaronScattering = new G4CMPPolaronScattering();
  polaronScattering->SetVerboseLevel(verboseLevel);

  // Register to polarons
  G4ParticleDefinition* epDrift = G4CMPDriftElectronPolaron::Definition();
  G4ParticleDefinition* hpDrift = G4CMPDriftHolePolaron::Definition();
  
  AddG4CMPProcess(polaronScattering, epDrift);
  AddG4CMPProcess(polaronScattering, hpDrift);

  // ... rest of code ...
  AddSecondaryProduction();
}
```

---

## BUILD CHECKLIST

### Before building:
- [ ] Copy `.hh` files to `library/include/`
- [ ] Copy `.cc` files to `library/src/`
- [ ] Add `#include "G4CMPPolaronScattering.hh"` to `G4CMPPhysics.cc`
- [ ] Add process registration code above

### Build steps:
```bash
cd /path/to/G4CMP/build
make clean
cmake ..
make -j4
```

### Expected compilation:
- Should compile without errors
- Two new library files: `libG4CMPPolaronScattering*.so`

---

## TESTING & VALIDATION

### Output files generated:
- `polaron_scattering.txt` — Detailed scattering events (position, energy loss, angle)

### Sample output:
```
Scattering Event
  Particle: G4CMPDriftElectronPolaron
  Mechanism: Impurity
  Energy: 0.050 eV
  Energy loss: 0.0 meV
  Scattering angle: 23.4 deg
  Position: (0.0, 0.01, 0.01) mm
  Time: 3.456789 ns
----------------------------------------
```

### Verify:
- ✓ Acoustic events show ~1 meV energy loss
- ✓ Impurity events show 0 energy loss
- ✓ Scattering angles are reasonable (0-180°)
- ✓ Most events are impurity scattering (at cascade energies)
- ✓ No particles stuck (step length > 0)

---

## DIAGNOSTIC OUTPUT

### Console output (if verboseLevel > 0):
```
=== PolaronScattering Event ===
  Particle: G4CMPDriftElectronPolaron
  Energy: 0.050 eV
  Mechanism: Impurity
  Angle: 45.2 deg | dE: 0.0 meV
```

### Enable verbose output:
```cpp
// In your macro
/process/list
/process/inactivate PolaronScattering  # Can toggle on/off

// Or in code:
G4ProcessManager* pm = polaron->GetProcessManager();
// Find PolaronScattering process and call SetVerboseLevel()
```

---

## FUTURE PARAMETERIZATION

### When ready to add temperature dependence:

1. **Make temperature global parameter:**
```cpp
class G4CMPPolaronScatteringRate {
  static G4double fTemperature;  // Replace constant with static
};
```

2. **Add setter method:**
```cpp
static void SetTemperature(G4double T) { fTemperature = T; }
```

3. **Update rate calculations:**
```cpp
fTemperatureFactor_acoustic = 1.0 + 0.5 * (fTemperature / fDebyeTemperature);
fScreeningFactor_impurity = std::sqrt(300.0 * kelvin / fTemperature);
```

4. **Call from macro:**
```cpp
/polaron/setTemperature 500 K
```

---

## PHYSICS NOTES FOR FUTURE REFINEMENT

### Acoustic scattering improvements:
- [ ] Replace fixed 1 meV with thermal distribution: `ΔE ~ k_B·T`
- [ ] Use velocity-dependent prefactor (currently uses average)
- [ ] Refine angle distribution (currently isotropic, could be peaked)

### Impurity scattering improvements:
- [ ] Implement peaked-forward angle distribution (most scattering at small angles)
- [ ] Add density-of-states correction
- [ ] Temperature-dependent screening (already coded, just make T dynamic)

### General improvements:
- [ ] Use actual polaron velocities from transport models
- [ ] Add material-dependent parameters (Germanium, GaAs, etc.)
- [ ] Implement proper mean-free-path statistics
- [ ] Add impact ionization threshold

---

## QUICK START: Running with Scattering

```bash
# 1. Compile
cd /path/to/g4cmpCharge/build
cmake ..
make -j4

# 2. Run with cascade + scattering
./g4cmpCharge macro/run/initialize.mac

# 3. Check output files
tail -50 polaron_scattering.txt
tail -50 LOPhononCascade.txt
tail -50 polaron_creation.txt
```

### Expected behavior:
1. LO cascade: bare carriers emit phonons (LOPhononCascade.txt)
2. Polaron formation: carrier converts at 48 meV (polaron_creation.txt)
3. Scattering: newly-formed polaron scatters by impurities (polaron_scattering.txt)

---

## FILES READY TO INTEGRATE

Location: `/Users/quantum/Documents/Claude/Projects/Polaron Downconversion/`

- `G4CMPPolaronScatteringRate.hh` ✓
- `G4CMPPolaronScatteringRate.cc` ✓
- `G4CMPPolaronScattering.hh` ✓
- `G4CMPPolaronScattering.cc` ✓

Next: Integrate into G4CMPPhysics and rebuild!
