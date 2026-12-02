# Methods to Add to G4CMPPolaronFormation

Add these public methods to `G4CMPPolaronFormation` class to support macro commands:

## In G4CMPPolaronFormation.hh (public section)

```cpp
public:
  // Runtime configuration via macro commands
  void SetPolaronFormationActive(G4bool active) { fActivated = active; }
  G4bool GetPolaronFormationActive() const { return fActivated; }

  void SetFormationEnergy(G4double energy) { fFormationEnergy = energy; }
  G4double GetFormationEnergy() const { return fFormationEnergy; }

  void SetPhononEfficiency(G4double eff) { 
    fPhononEfficiency = (eff >= 0.0 && eff <= 1.0) ? eff : 0.75; 
  }
  G4double GetPhononEfficiency() const { return fPhononEfficiency; }

  void SetVerboseLevel(G4int level) { verboseLevel = level; }
  G4int GetVerboseLevel() const { return verboseLevel; }

  G4CMPPolaronMessenger* CreateMessenger();
```

## In G4CMPPolaronFormation.hh (private section)

Add these member variables:

```cpp
private:
  // Runtime configuration (modified via macro commands)
  G4bool fActivated;                    // Enable/disable formation
  G4double fFormationEnergy;            // eV (default: 0.75)
  G4double fPhononEfficiency;           // 0.0-1.0 (default: 0.75)
  G4CMPPolaronMessenger* fMessenger;    // Owns messenger object
```

## In G4CMPPolaronFormation.cc (Constructor)

Update constructor to initialize new members and create messenger:

```cpp
G4CMPPolaronFormation::G4CMPPolaronFormation(const G4String& processName)
    : G4VDiscreteProcess(processName, fUserDefined),
      fActivated(true),                        // Default: ON
      fFormationEnergy(0.75),                  // eV (validated)
      fPhononEfficiency(0.75),                 // 75% phonons, 25% heat
      fMessenger(nullptr),
      verboseLevel(0) {
  
  SetProcessSubType(323);
  
  // Create messenger for macro commands
  fMessenger = CreateMessenger();
  
  if (verboseLevel > 0) {
    G4cout << "\n=== G4CMPPolaronFormation Created ===" << G4endl;
    G4cout << "  Formation Energy: " << fFormationEnergy << " eV" << G4endl;
    G4cout << "  LO Phonon Energy: " << HW_LO << " eV" << G4endl;
    G4cout << "  Phonon Efficiency: " << fPhononEfficiency * 100 << "%" << G4endl;
    G4cout << "====================================\n" << G4endl;
  }
}
```

## In G4CMPPolaronFormation.cc (Add new methods)

```cpp
G4CMPPolaronMessenger* G4CMPPolaronFormation::CreateMessenger() {
  return new G4CMPPolaronMessenger(this);
}
```

## In G4CMPPolaronFormation.cc (PostStepDoIt)

Update to use runtime-configurable parameters:

```cpp
G4VParticleChange* G4CMPPolaronFormation::PostStepDoIt(const G4Track& aTrack,
                                                       const G4Step& aStep) {
  aParticleChange.Initialize(aTrack);

  // Skip if deactivated via macro command
  if (!fActivated) {
    return &aParticleChange;
  }

  G4int trackID = aTrack.GetTrackID();

  // Mark this carrier as having formed polaron
  if (polaronFormed.count(trackID) == 0) {
    polaronFormed.insert(trackID);

    // ... rest of implementation uses fFormationEnergy and fPhononEfficiency ...
    // EmitPolaronPhonons() uses fFormationEnergy and fPhononEfficiency
  }

  return &aParticleChange;
}
```

## In G4CMPPolaronFormation.cc (EmitPolaronPhonons)

Update to use runtime parameters:

```cpp
void G4CMPPolaronFormation::EmitPolaronPhonons(const G4Track& aTrack,
                                               G4ParticleChange& aParticleChange) {
  // ... existing code ...

  // Use runtime-configurable parameters
  G4double formationEnergyEff = fFormationEnergy * eV * fPhononEfficiency;
  G4double phononCount = formationEnergyEff / (HW_LO * eV);
  G4int numPhonons = std::max(1, (G4int)(phononCount + 0.5));

  // ... rest of implementation ...
}
```

## Include Header

Add to G4CMPPolaronFormation.cc includes:

```cpp
#include "G4CMPPolaronMessenger.hh"
```

---

## Summary of Changes

| Component | Change | Purpose |
|-----------|--------|---------|
| **Constructor** | Initialize fActivated, fFormationEnergy, fPhononEfficiency | Set defaults |
| **Constructor** | Create messenger: `fMessenger = CreateMessenger()` | Enable macro commands |
| **PostStepDoIt()** | Check `if (!fActivated)` | Allow runtime on/off |
| **EmitPolaronPhonons()** | Use `fFormationEnergy` and `fPhononEfficiency` | Use runtime values |
| **Getters/Setters** | Add 8 public methods | Messenger access |
| **CreateMessenger()** | New method | Create messenger instance |

---

## Usage After Adding Methods

```geant4
# Interactive Geant4 shell or macro file:

# Check status
/process/polaron/active true

# Change formation energy (no recompilation!)
/process/polaron/formationEnergy 0.5 eV
/run/beamOn 100

/process/polaron/formationEnergy 1.0 eV
/run/beamOn 100

# Change phonon efficiency
/process/polaron/phononEfficiency 0.5
/run/beamOn 100

/process/polaron/phononEfficiency 0.9
/run/beamOn 100

# Disable polaron formation
/process/polaron/active false
/run/beamOn 100

# Turn back on
/process/polaron/active true
/run/beamOn 100

# Toggle verbose output
/process/polaron/verbose
/run/beamOn 10
```

---

## G4CMP Pattern (What We're Following)

```
User Macro File
       ↓
    Geant4 Command Interpreter
       ↓
G4CMPPolaronMessenger::SetNewValue()
       ↓
G4CMPPolaronFormation::Set*() methods
       ↓
Member variables updated
       ↓
PostStepDoIt() uses updated values
```

This is identical to:
- G4CMPConfigMessenger ↔ G4CMPConfigManager
- We're just following the same pattern with:
- G4CMPPolaronMessenger ↔ G4CMPPolaronFormation

---

**Implementation Time**: ~30 minutes
**Files to modify**: 1 (G4CMPPolaronFormation.hh/cc)
**Files to create**: 2 (G4CMPPolaronMessenger.hh/cc) - Already provided in FINAL versions
**Build impact**: Add 2 source files to CMakeLists.txt or GNUmakefile

