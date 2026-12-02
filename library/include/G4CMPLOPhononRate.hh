/***********************************************************************\
 * This software is licensed under the terms of the GNU General Public *
 * License version 3 or later. See G4CMP/LICENSE for the full license. *
\***********************************************************************/

/// \file library/include/G4CMPLOPhononRate.hh
/// \brief Froehlich (polar LO phonon) emission rate for a single-band
///	carrier, summed over the lattice's LO modes (config 'loMode').
///
/// Per mode s (energy hbar w_s, coupling alpha_s), at carrier energy E:
///
///   Gamma_s(E) = alpha_s w_s (N_s + 1) F(E/hbar w_s),
///   F(u) = (2/sqrt(u)) ln(sqrt(u) + sqrt(u-1))  for u > 1, else 0,
///   N_s = 1/(exp(hbar w_s/kT) - 1).
///
/// This is the golden-rule result for parabolic bands (Callen 1949;
/// Ridley, Quantum Processes in Semiconductors), with no factor of pi.
/// Absorption (proportional to N_s) is not included: at mK, N_s ~ 0.
///
/// Anisotropy: modes polarized E || c contribute with weight cos^2(theta_q),
/// E perp c with sin^2(theta_q), theta_q the angle between the phonon
/// wavevector and c (lattice z).  Rate() returns the sum with unit weights,
/// an upper bound; a process applies the weight to each sampled q by
/// rejection (thinning), which reproduces the weighted rate exactly.
/// DirectionAveragedRate() uses <cos^2> = 1/3, <sin^2> = 2/3.
//
// 20261201  I. Hernandez -- Six-mode Froehlich rate for sapphire polarons.

#ifndef G4CMPLOPhononRate_hh
#define G4CMPLOPhononRate_hh 1

#include "G4CMPVScatteringRate.hh"
#include "G4ThreeVector.hh"


class G4CMPLOPhononRate : public G4CMPVScatteringRate {
public:
  G4CMPLOPhononRate() : G4CMPVScatteringRate("LOPhonon") {;}
  virtual ~G4CMPLOPhononRate() {;}

  // Upper-bound rate (unit angular weights) for track's kinetic energy
  virtual G4double Rate(const G4Track& aTrack) const;

  // Next LO emission threshold above Eabove (0 if none)
  virtual G4double Threshold(G4double Eabove=0.) const;

  // Energy-based interface; uses lattice from SetLattice()/LoadDataForTrack()
  G4double ModeRate(G4int imode, G4double Ekin) const;	// Unit weight
  G4double TotalRate(G4double Ekin) const;		// Sum, unit weights
  G4double DirectionAveragedRate(G4double Ekin) const;	// 1/3, 2/3 weights

  // Angular weight of mode for phonon wavevector direction in lattice frame
  G4double ModeWeight(G4int imode, const G4ThreeVector& qLattice) const;

  // Dimensionless energy dependence F(u), u = E/(hbar omega)
  static G4double CallenF(G4double u);

  // Bose-Einstein occupation for phonon energy at temperature
  static G4double BoseOccupation(G4double hbarOmega, G4double temperature);
};

#endif	/* G4CMPLOPhononRate_hh */
