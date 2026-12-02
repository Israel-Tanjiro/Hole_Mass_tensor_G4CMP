# G4CMP Macro Command System for Polaron Formation

## Overview

This guide shows how to implement G4CMP macro commands to activate/deactivate polaron formation at runtime without recompilation.

---

## G4CMP Macro System Architecture

G4CMP uses `G4CMPConfigManager` to handle configuration parameters. The pattern is:

```
User macro file (.mac)
    ↓
Geant4 command interpreter
    ↓
G4CMPConfigManager (or derived manager)
    ↓
Static properties in physics process classes
    ↓
PostStepDoIt() uses static values
```

### Key Classes

**G4CMPConfigManager**: Central configuration hub
- Stores verbosity level
- Manages global physics settings
- Accessed via `G4CMPConfigManager::GetVerboseLevel()`

**Custom Messenger Classes**: Handle specific command groups
- Inherit from `G4UImessenger`
- Define commands in constructor
- Implement SetNewValue() for command handling

---

## Implementation Pattern for Polaron Commands

### Step 1: Create G4CMPPolaronMessenger Class

Create new files:
- `G4CMPPolaronMessenger.hh`
- `G4CMPPolaronMessenger.cc`

#### Header File (G4CMPPolaronMessenger.hh)

```cpp
#ifndef G4CMPPolaronMessenger_h
#define G4CMPPolaronMessenger_h 1

#include "G4UImessenger.hh"
#include "G4UIdirectory.hh"
#include "G4UIcommand.hh"
#include "G4UIcmdWithABool.hh"
#include "G4UIcmdWithADoubleAndUnit.hh"
#include "G4UIcmdWithoutParameter.hh"

class G4CMPPolaronFormation;

/// \class G4CMPPolaronMessenger
/// \brief User interface commands for polaron formation process
///
/// Available commands:
/// /process/polaron/active true|false          - Enable/disable formation
/// /process/polaron/alpha <value>              - Set Fröhlich coupling constant
/// /process/polaron/formationEnergy <E> [unit] - Set Stokes shift
/// /process/polaron/verbose true|false         - Toggle debug output

class G4CMPPolaronMessenger : public G4UImessenger {
public:
  explicit G4CMPPolaronMessenger(G4CMPPolaronFormation* process);
  virtual ~G4CMPPolaronMessenger();

  virtual void SetNewValue(G4UIcommand* command, G4String newValues);

private:
  G4CMPPolaronFormation* fProcess;

  // Command directory
  G4UIdirectory* fPolaronDir;

  // Individual commands
  G4UIcmdWithABool* fActiveCmd;
  G4UIcmdWithADoubleAndUnit* fFormationEnergyCmd;
  G4UIcmdWithADoubleAndUnit* fPhononEfficiencyCmd;
  G4UIcmdWithoutParameter* fVerboseCmd;

  // For future: temperature-dependent variants
  // G4UIcmdWithADouble* fAlphaCouplingCmd;
};

#endif  // G4CMPPolaronMessenger_h
```

#### Implementation File (G4CMPPolaronMessenger.cc)

```cpp
#include "G4CMPPolaronMessenger.hh"
#include "G4CMPPolaronFormation.hh"
#include "G4UIdirectory.hh"
#include "G4UIcmdWithABool.hh"
#include "G4UIcmdWithADoubleAndUnit.hh"
#include "G4UIcmdWithoutParameter.hh"
#include "G4SystemOfUnits.hh"
#include <iostream>

G4CMPPolaronMessenger::G4CMPPolaronMessenger(G4CMPPolaronFormation* process)
    : fProcess(process) {
  // Create command directory
  fPolaronDir = new G4UIdirectory("/process/polaron/");
  fPolaronDir->SetGuidance("Polaron formation process commands");

  // Command: /process/polaron/active
  fActiveCmd = new G4UIcmdWithABool("/process/polaron/active", this);
  fActiveCmd->SetGuidance("Enable/disable polaron formation");
  fActiveCmd->SetGuidance("true : polaron formation ON");
  fActiveCmd->SetGuidance("false : polaron formation OFF (carriers remain bare)");
  fActiveCmd->SetParameterName("active", false);
  fActiveCmd->SetDefaultValue(true);
  fActiveCmd->AvailableForStates(G4State_PreInit, G4State_Idle);

  // Command: /process/polaron/formationEnergy
  fFormationEnergyCmd = new G4UIcmdWithADoubleAndUnit(
      "/process/polaron/formationEnergy", this);
  fFormationEnergyCmd->SetGuidance("Set polaron formation energy (Stokes shift)");
  fFormationEnergyCmd->SetGuidance("Physics range: 0.5 - 1.0 eV");
  fFormationEnergyCmd->SetGuidance("Default: 0.75 eV (literature-validated)");
  fFormationEnergyCmd->SetParameterName("energy", false);
  fFormationEnergyCmd->SetUnitCategory("Energy");
  fFormationEnergyCmd->SetDefaultValue(0.75);
  fFormationEnergyCmd->SetDefaultUnit("eV");
  fFormationEnergyCmd->AvailableForStates(G4State_PreInit);

  // Command: /process/polaron/phononEfficiency
  fPhononEfficiencyCmd = new G4UIcmdWithADoubleAndUnit(
      "/process/polaron/phononEfficiency", this);
  fPhononEfficiencyCmd->SetGuidance("Set fraction of formation energy → phonons");
  fPhononEfficiencyCmd->SetGuidance("Range: 0.5 - 0.8 (rest → heat)");
  fPhononEfficiencyCmd->SetGuidance("Default: 0.75");
  fPhononEfficiencyCmd->SetParameterName("efficiency", false);
  fPhononEfficiencyCmd->SetDefaultValue(0.75);
  fPhononEfficiencyCmd->AvailableForStates(G4State_PreInit);

  // Command: /process/polaron/verbose
  fVerboseCmd = new G4UIcmdWithoutParameter("/process/polaron/verbose", this);
  fVerboseCmd->SetGuidance("Toggle verbose output for polaron formation");
  fVerboseCmd->AvailableForStates(G4State_PreInit, G4State_Idle);
}

G4CMPPolaronMessenger::~G4CMPPolaronMessenger() {
  delete fActiveCmd;
  delete fFormationEnergyCmd;
  delete fPhononEfficiencyCmd;
  delete fVerboseCmd;
  delete fPolaronDir;
}

void G4CMPPolaronMessenger::SetNewValue(G4UIcommand* command, G4String newValues) {
  if (!fProcess) return;

  if (command == fActiveCmd) {
    G4bool active = fActiveCmd->GetNewBoolValue(newValues);
    fProcess->SetPolaronFormationActive(active);
    G4cout << "Polaron formation: " << (active ? "ON" : "OFF") << G4endl;

  } else if (command == fFormationEnergyCmd) {
    G4double energy = fFormationEnergyCmd->GetNewDoubleValue(newValues);
    fProcess->SetFormationEnergy(energy);
    G4cout << "Formation energy set to " << energy / eV << " eV" << G4endl;

  } else if (command == fPhononEfficiencyCmd) {
    G4double eff = fPhononEfficiencyCmd->GetNewDoubleValue(newValues);
    if (eff < 0.0 || eff > 1.0) {
      G4cerr << "ERROR: Efficiency must be between 0 and 1" << G4endl;
      return;
    }
    fProcess->SetPhononEfficiency(eff);
    G4cout << "Phonon efficiency set to " << eff * 100 << "%" << G4endl;

  } else if (command == fVerboseCmd) {
    fProcess->SetVerboseLevel(fProcess->GetVerboseLevel() == 0 ? 1 : 0);
    G4cout << "Verbose: " << (fProcess->GetVerboseLevel() > 0 ? "ON" : "OFF") << G4endl;
  }
}
```

### Step 2: Modify G4CMPPolaronFormation Class

Add these to the header file (G4CMPPolaronFormation.hh):

```cpp
public:
  // Runtime configuration via macro commands
  void SetPolaronFormationActive(G4bool active) { fActivated = active; }
  G4bool GetPolaronFormationActive() const { return fActivated; }

  void SetFormationEnergy(G4double energy) { fFormationEnergy = energy; }
  G4double GetFormationEnergy() const { return fFormationEnergy; }

  void SetPhononEfficiency(G4double eff) { fPhononEfficiency = eff; }
  G4double GetPhononEfficiency() const { return fPhononEfficiency; }

  void SetVerboseLevel(G4int level) { verboseLevel = level; }
  G4int GetVerboseLevel() const { return verboseLevel; }

  G4CMPPolaronMessenger* CreateMessenger();

private:
  // Runtime configuration (modifiable via commands)
  G4bool fActivated;
  G4double fFormationEnergy;       // eV
  G4double fPhononEfficiency;      // 0.0-1.0
  G4CMPPolaronMessenger* fMessenger;
```

Add to the implementation (G4CMPPolaronFormation.cc):

```cpp
G4CMPPolaronFormation::G4CMPPolaronFormation(const G4String& processName)
    : G4VDiscreteProcess(processName, fUserDefined),
      fActivated(true),                          // Default: ON
      fFormationEnergy(0.75),                    // eV (validated)
      fPhononEfficiency(0.75),                   // 75% to phonons, 25% to heat
      fMessenger(nullptr),
      verboseLevel(0) {
  SetProcessSubType(323);
  fMessenger = CreateMessenger();
}

G4CMPPolaronMessenger* G4CMPPolaronFormation::CreateMessenger() {
  return new G4CMPPolaronMessenger(this);
}

G4VParticleChange* G4CMPPolaronFormation::PostStepDoIt(const G4Track& aTrack,
                                                       const G4Step& aStep) {
  // Skip if deactivated
  if (!fActivated) {
    aParticleChange.Initialize(aTrack);
    return &aParticleChange;
  }

  // ... rest of implementation uses fFormationEnergy, fPhononEfficiency ...
}
```

---

## Usage Examples

### Example 1: Disable Polaron Formation

```
# Run without polaron physics
/process/polaron/active false
/run/beamOn 1000
```

### Example 2: Scan Formation Energy

```
# Study effect of formation energy
/process/polaron/active true

/process/polaron/formationEnergy 0.5 eV
/run/beamOn 1000
# Results saved to output_0.5eV/

/process/polaron/formationEnergy 0.75 eV
/run/beamOn 1000
# Results saved to output_0.75eV/

/process/polaron/formationEnergy 1.0 eV
/run/beamOn 1000
# Results saved to output_1.0eV/
```

### Example 3: Compare Phonon Efficiency Effects

```
# How much energy goes to phonons vs heat?

/process/polaron/formationEnergy 1.0 eV
/process/polaron/phononEfficiency 0.5
/run/beamOn 1000
# 50% phonons, 50% heat

/process/polaron/phononEfficiency 0.75
/run/beamOn 1000
# 75% phonons, 25% heat

/process/polaron/phononEfficiency 0.9
/run/beamOn 1000
# 90% phonons, 10% heat
```

### Example 4: Debug Output

```
# Enable verbose polaron logging
/process/polaron/verbose
/process/polaron/active true
/run/beamOn 10
# See detailed formation info for each carrier
```

---

## Integration with G4CMPPhysics

Update `G4CMPPhysics::ConstructProcess()`:

```cpp
void G4CMPPhysics::ConstructProcess() {
  // ... existing code ...

  G4VProcess* polaron = new G4CMPPolaronFormation();
  
  // Only register if activated (check at physics initialization)
  if (G4CMPConfigManager::GetInstance()->IsPolaronFormationActive()) {
    AddG4CMPProcess(polaron, G4CMPDriftElectron::Definition());
    AddG4CMPProcess(polaron, G4CMPDriftHole::Definition());
  } else {
    G4cout << "Polaron formation disabled via configuration" << G4endl;
    delete polaron;
  }

  // ... rest of physics ...
}
```

---

## Advanced: Conditional Physics

To support on/off switching at runtime (not just initialization):

```cpp
G4VParticleChange* G4CMPPolaronFormation::PostStepDoIt(...) {
  aParticleChange.Initialize(aTrack);

  // Runtime check: can disable/enable between events
  if (!fActivated) {
    // Carrier forms no polaron
    return &aParticleChange;
  }

  // ... full polaron formation ...
  return &aParticleChange;
}
```

This allows:
```
/process/polaron/active true
/run/beamOn 500

/process/polaron/active false
/run/beamOn 500
# Half the events with polaron, half without → comparison
```

---

## Testing the Macro System

### Quick Test Script

Save as `test_polaron_commands.mac`:

```
# Test polaron macro commands

# Test 1: Disable polaron formation
/process/polaron/active false
/run/beamOn 100
# Should see no polaron formation messages

# Test 2: Re-enable with verbose
/process/polaron/active true
/process/polaron/verbose
/run/beamOn 10
# Should see detailed formation info

# Test 3: Change formation energy
/process/polaron/formationEnergy 1.0 eV
/run/beamOn 50

/process/polaron/formationEnergy 0.5 eV
/run/beamOn 50

# Test 4: Check phonon efficiency
/process/polaron/phononEfficiency 0.5
/run/beamOn 25

/process/polaron/phononEfficiency 0.9
/run/beamOn 25
```

Run with:
```bash
Geant4_Executable -m test_polaron_commands.mac
```

---

## Validation Checklist

- [ ] Commands parse correctly (no typos in command paths)
- [ ] `/process/polaron/active false` disables polaron formation
- [ ] `/process/polaron/active true` re-enables formation
- [ ] Formation energy updates are reflected in output
- [ ] Phonon efficiency affects phonon count appropriately
- [ ] Verbose toggle controls debug output
- [ ] Commands can be changed between runs
- [ ] Macro file can be executed from Geant4 shell

---

## Performance Considerations

### Runtime Overhead (Negligible)

- Single bool check: ~1 clock cycle per PostStepDoIt
- Macro parsing: Only at initialization or command execution
- No performance impact during event loop

### Memory Overhead

- Messenger class: ~2 KB
- Command objects: ~1 KB each
- Total: ~10 KB (negligible for G4CMP)

---

## Future Enhancements

1. **Temperature-dependent α coupling**:
   ```cpp
   /process/polaron/alphaCoupling 1.2
   ```

2. **Mode weighting adjustments**:
   ```cpp
   /process/polaron/longModeWeight 0.5
   /process/polaron/transSlowWeight 0.3
   /process/polaron/transFastWeight 0.2
   ```

3. **Phonon energy distribution**:
   ```cpp
   /process/polaron/phononEnergyMin 0.030 eV
   /process/polaron/phononEnergyMax 0.100 eV
   ```

4. **Parameter sweeps**:
   ```cpp
   /process/polaron/parameterScan formationEnergy 0.5 1.0 0.1 eV
   # Automatically runs multiple events with different energies
   ```

---

## References

- **G4 User Interface Guide**: https://geant4-userdoc.web.cern.ch/UsersGuides/GUIGuide/html/
- **G4UIcommand Classes**: G4UIcmdWithABool, G4UIcmdWithADoubleAndUnit
- **G4CMP Example**: G4CMPConfigManager pattern in existing code

---

**Status**: Ready for Implementation
**Integration Time**: ~2-3 hours
**Complexity**: Medium (follows standard G4 patterns)

