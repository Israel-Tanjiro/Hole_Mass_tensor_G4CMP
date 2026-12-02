/***********************************************************************\
 * This software is licensed under the terms of the GNU General Public *
 * License version 3 or later. See G4CMP/LICENSE for the full license. *
\***********************************************************************/

/// \file include/G4PhononPolaronGeneration.hh
/// \brief Geant4 process for polaron generation from phonon downconversion.

#ifndef G4PhononPolaronGeneration_h
#define G4PhononPolaronGeneration_h

#include "G4VPhononProcess.hh"

class G4CMPPolaronGeneration;
class G4CMPPolaronGenerationRate;
class G4ParticleDefinition;
class G4Step;
class G4String;
class G4Track;
class G4VParticleChange;

class G4PhononPolaronGeneration : public G4VPhononProcess {
public:
  explicit G4PhononPolaronGeneration(const G4String& aName = "phononPolaronGeneration");
  virtual ~G4PhononPolaronGeneration();

  /// Load data for track (forwarded to generation utility)
  virtual void LoadDataForTrack(const G4Track* track, G4bool overrideMomentumReset = false);

  /// Set verbose level (propagated to generation utility)
  virtual void SetVerboseLevel(G4int vb);

  /// Main process entry point
  virtual G4VParticleChange* PostStepDoIt(const G4Track& aTrack, const G4Step& aStep);

  /// Applicability: accepts phonons (rate gates on energy)
  virtual G4bool IsApplicable(const G4ParticleDefinition& aPD);

private:
  G4CMPPolaronGeneration* polaronGeneration;  ///< Kinematics utility
};

#endif // G4PhononPolaronGeneration_h
