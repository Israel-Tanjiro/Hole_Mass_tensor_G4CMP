/***********************************************************************\
 * This software is licensed under the terms of the GNU General Public *
 * License version 3 or later. See G4CMP/LICENSE for the full license. *
\***********************************************************************/

/// \file include/G4CMPLOPhononEmission.hh
/// \brief LO phonon emission cascade for bare carriers (pre-polaron)

#ifndef G4CMPLOPhononEmission_h
#define G4CMPLOPhononEmission_h

#include "G4CMPVDriftProcess.hh"
#include <fstream>

class G4ParticleChange;
class G4Step;
class G4Track;
class G4VProcess;

class G4CMPLOPhononEmission : public G4CMPVDriftProcess {
public:
  G4CMPLOPhononEmission(const G4String& aName = "G4CMPLOPhononEmission");
  virtual ~G4CMPLOPhononEmission();

  /// Main process entry point
  virtual G4VParticleChange* PostStepDoIt(const G4Track& aTrack,
                                          const G4Step& aStep);

  /// Check if particle type is applicable (electron or hole)
  virtual G4bool IsApplicable(const G4ParticleDefinition& aPD);

  /// Set verbose level
  virtual void SetVerboseLevel(G4int vb);

private:
  /// Sample LO phonon energy from active modes
  G4double SampleLOPhononEnergy(G4double Ekin) const;

  /// Sample LO phonon direction (isotropic in Fröhlich approximation)
  G4ThreeVector SampleLOPhononDirection() const;

  /// Create acoustic phonon secondary from LO energy
  G4Track* CreateAcousticPhonon(const G4Track& aTrack,
                                G4double E_LO,
                                const G4ThreeVector& direction);

  /// Log cascade event for diagnostics
  void LogCascadeEvent(const G4Track& aTrack,
                       G4double E_LO,
                       G4double E_recoil);

  // Diagnostic output file
  mutable std::ofstream output;
};

#endif  // G4CMPLOPhononEmission_h
