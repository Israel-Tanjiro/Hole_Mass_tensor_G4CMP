/***********************************************************************\
 * This software is licensed under the terms of the GNU General Public *
 * License version 3 or later. See G4CMP/LICENSE for the full license. *
\***********************************************************************/

/// \file include/G4CMPPolaronGeneration.hh
/// \brief Polaron pair generation kinematics from phonon downconversion.

#ifndef G4CMPPolaronGeneration_h
#define G4CMPPolaronGeneration_h

#include "G4String.hh"
#include "G4ThreeVector.hh"
#include "G4VProcess.hh"
#include <cstddef>

class G4ParticleChange;
class G4ParticleDefinition;
class G4Step;
class G4Track;

class G4CMPPolaronGeneration {
public:
  /// Energy conservation modes for polaron pair generation
  enum EnergyConservationMode {
    MODE_FULL_ABSORPTION,        ///< Option A: E_e = E_h = E_phonon/2
    MODE_MASS_WEIGHTED,          ///< Option B: E split by m_h/m_e ratio
    MODE_THRESHOLD_PLUS_EXCESS   ///< Option C: Each gets E_threshold + excess/2
  };

  explicit G4CMPPolaronGeneration(const G4VProcess* theProcess = 0);
  ~G4CMPPolaronGeneration() = default;

  /// Main entry point: generate polaron pair
  void DoGeneration(const G4Track& aTrack, const G4Step& step,
                    G4ParticleChange& aParticleChange);

  /// Setters
  void SetVerboseLevel(G4int vb) { verboseLevel = vb; }
  void SetEnergyConservationMode(EnergyConservationMode mode);

  /// Getters
  G4int GetVerboseLevel() const { return verboseLevel; }
  static EnergyConservationMode GetEnergyConservationMode();

  /// Placeholder for framework integration
  void LoadDataForTrack(const G4Track*, G4bool = false) {}

private:
  /// Generate electron + hole polaron pair
  void MakePolaronSecondaries(const G4Track& aTrack,
                              G4ParticleChange& aParticleChange);

  /// Distribute energy between electron and hole based on mode
  void ComputeEnergyDistribution(G4double E_phonon,
                                 G4ParticleDefinition* electronPol,
                                 G4ParticleDefinition* holePol,
                                 G4double& E_electron,
                                 G4double& E_hole) const;

  /// Spherical coordinates (r, theta, phi) to Cartesian
  G4ThreeVector SphericalToCartesian(G4double r, G4double theta,
                                     G4double phi) const;

  /// Log generation event to file
  void LogGenerationToFile(const G4Track& aTrack,
                           const G4ThreeVector& dir_electron, G4double E_electron,
                           const G4ThreeVector& dir_hole, G4double E_hole,
                           G4double theta_e, G4double theta_h,
                           G4double phi_e, G4double phi_h);

  // Member data
  G4int verboseLevel;
  G4String procName;

  // Static (shared across instances)
  static EnergyConservationMode fEnergyMode;
};

#endif // G4CMPPolaronGeneration_h
