/***********************************************************************\
 * This software is licensed under the terms of the GNU General Public *
 * License version 3 or later. See G4CMP/LICENSE for the full license. *
\***********************************************************************/

/// \file include/G4CMPPolaronGenerationRate.hh
/// \brief Rate model for polaron generation from phonon downconversion.

#ifndef G4CMPPolaronGenerationRate_h
#define G4CMPPolaronGenerationRate_h

#include "G4VPhononRateModel.hh"
#include "G4PhysicalConstants.hh"
#include "G4SystemOfUnits.hh"

class G4Track;

class G4CMPPolaronGenerationRate : public G4VPhononRateModel {
public:
  G4CMPPolaronGenerationRate();
  virtual ~G4CMPPolaronGenerationRate() = default;

  /// Main rate calculation (called by framework)
  virtual G4double Rate(const G4Track& aTrack) const;

  /// Setters for tunable parameters
  void SetOpticalFrequency(G4double freq);
  void SetRatePrefactor(G4double A);
  void SetRateExponent(G4double alpha);
  void SetEnergyThreshold(G4double E_th);

  /// Getters
  G4double GetOpticalFrequency() const;
  G4double GetEnergyThreshold() const;
  G4double GetRatePrefactor() const;
  G4double GetRateExponent() const;

private:
  /// Compute threshold energy from optical frequency
  void ComputeThresholdEnergy();

  // Static parameters (shared across all instances)
  static G4double fOpticalFrequency;    ///< Optical phonon frequency
  static G4double fEnergyThreshold;     ///< E_th = hbar * 2π * f_opt
  static G4double fRatePrefactor;       ///< A: prefactor in Γ(E)
  static G4double fRateExponent;        ///< α: exponent in (E - E_th)^α
};

#endif // G4CMPPolaronGenerationRate_h
