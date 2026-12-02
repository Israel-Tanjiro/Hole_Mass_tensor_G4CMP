/***********************************************************************\
 * This software is licensed under the terms of the GNU General Public *
 * License version 3 or later. See G4CMP/LICENSE for the full license. *
\***********************************************************************/

/// \file include/G4CMPLOPhononEmissionRate.hh
/// \brief LO phonon emission rate for polaron formation cascade
///        Callen (1949) / Fröhlich (1954) formula

#ifndef G4CMPLOPhononEmissionRate_hh
#define G4CMPLOPhononEmissionRate_hh 1

#include "G4CMPVScatteringRate.hh"

class G4Track;

class G4CMPLOPhononEmissionRate : public G4CMPVScatteringRate {
public:
  G4CMPLOPhononEmissionRate();
  virtual ~G4CMPLOPhononEmissionRate() {;}

  /// Main rate calculation: Γ_LO(E) for all active LO modes
  virtual G4double Rate(const G4Track& aTrack) const;

  /// Threshold identification for cascade
  virtual G4double Threshold(G4double Eabove=0.) const;

  /// Get the LO energy threshold (lowest mode frequency)
  G4double GetLOThreshold() const { return fMinLOEnergy; }

  /// Check if carrier has enough energy for LO emission
  G4bool CanEmitLO(G4double Ekin) const { return Ekin > fMinLOEnergy; }

  /// Get number of LO modes
  G4int GetNumLOModes() const { return fNumModes; }

  /// Get i-th LO mode energy
  G4double GetLOModeEnergy(G4int i) const;

  /// Get i-th LO mode coupling constant
  G4double GetLOModeCoupling(G4int i) const;

private:
  /// Shape function F(u) = (1/√u) * ln[(1+√(1-1/u))/(1-√(1-1/u))]
  G4double ShapeFunction(G4double u) const;

  /// Single-mode rate: Γ(E) = π·α_F·ω·F(u)
  G4double SingleModeRate(G4double Ekin, G4int mode_idx) const;

  // ─── Sapphire LO modes (hardcoded, from Heinz et al. 2003) ───────
  static constexpr G4int fNumModes = 6;

  // LO mode frequencies [meV]
  static constexpr G4double fLOFrequencies[fNumModes] = {
    48.0,   // Eu-LO1
    59.7,   // Eu-LO2
    63.3,   // A2u-LO1
    78.1,   // Eu-LO3
    109.0,  // A2u-LO2
    112.0   // Eu-LO4
  };

  // Fröhlich coupling constants [dimensionless]
  static constexpr G4double fFroehlichCoupling[fNumModes] = {
    0.0261,  // Eu-LO1
    0.5203,  // Eu-LO2
    0.0038,  // A2u-LO1
    0.0053,  // Eu-LO3
    0.3526,  // A2u-LO2
    0.4521   // Eu-LO4
  };

  // Minimum LO energy (lowest mode)
  mutable G4double fMinLOEnergy;

  // Total coupling (sum of all modes)
  static constexpr G4double fTotalCoupling = 1.3602;
};

#endif  /* G4CMPLOPhononEmissionRate_hh */
