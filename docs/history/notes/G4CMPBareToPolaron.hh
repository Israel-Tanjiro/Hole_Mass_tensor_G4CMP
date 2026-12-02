/***********************************************************************\
 * This software is licensed under the terms of the GNU General Public *
 * License version 3 or later. See G4CMP/LICENSE for the full license. *
\***********************************************************************/

/// \file include/G4CMPBareToPolaron.hh
/// \brief Process to convert bare carriers to polarons

#ifndef G4CMPBareToPolaron_h
#define G4CMPBareToPolaron_h

#include "G4VDiscreteProcess.hh"

class G4ParticleChange;
class G4Step;
class G4Track;
class G4ParticleDefinition;

class G4CMPBareToPolaron : public G4VDiscreteProcess {
public:
  explicit G4CMPBareToPolaron(const G4String& aName = "G4CMPBareToPolaron");
  virtual ~G4CMPBareToPolaron();

  /// Get mean free path (instantaneous trigger based on energy)
  virtual G4double GetMeanFreePath(const G4Track& aTrack,
                                    G4double previousStepSize,
                                    G4ForceCondition* condition);

  /// Main process: check if conversion should occur
  virtual G4VParticleChange* PostStepDoIt(const G4Track& aTrack,
                                          const G4Step& aStep);

  /// Check applicability
  virtual G4bool IsApplicable(const G4ParticleDefinition& aPD);

  /// Get formation threshold energy
  G4double GetThresholdEnergy() const { return fThresholdEnergy; }

  /// Set formation threshold energy
  void SetThresholdEnergy(G4double E_th) { fThresholdEnergy = E_th; }

  /// Set verbose level
  void SetVerboseLevel(G4int vb) { verboseLevel = vb; }

private:
  /// Convert bare electron to electron polaron
  G4ParticleDefinition* GetElectronPolaronDefinition();

  /// Convert bare hole to hole polaron
  G4ParticleDefinition* GetHolePolaronDefinition();

  /// Check if particle is a bare carrier
  G4bool IsBareElectron(const G4ParticleDefinition* pd) const;
  G4bool IsBareHole(const G4ParticleDefinition* pd) const;

  // Formation threshold: when E_k drops below this, form polaron
  // Default: 48 meV (lowest LO mode in Sapphire)
  G4double fThresholdEnergy;

  // Polaron definitions (cached)
  G4ParticleDefinition* fElectronPolaron;
  G4ParticleDefinition* fHolePolaron;

  // Diagnostic counter
  G4int fPolaronsFormed;
  G4int verboseLevel;
};

#endif  // G4CMPBareToPolaron_h
