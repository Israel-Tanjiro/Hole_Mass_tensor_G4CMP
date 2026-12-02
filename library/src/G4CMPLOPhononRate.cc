/***********************************************************************\
 * This software is licensed under the terms of the GNU General Public *
 * License version 3 or later. See G4CMP/LICENSE for the full license. *
\***********************************************************************/

/// \file library/src/G4CMPLOPhononRate.cc
/// \brief Froehlich (polar LO phonon) emission rate, summed over LO modes.
///	See header for the formula and conventions.
//
// 20261201  I. Hernandez -- Six-mode Froehlich rate for sapphire polarons.

#include "G4CMPLOPhononRate.hh"
#include "G4CMPUtils.hh"
#include "G4LatticePhysical.hh"
#include "G4PhysicalConstants.hh"
#include "G4SystemOfUnits.hh"
#include "G4Track.hh"
#include <algorithm>
#include <cfloat>
#include <cmath>


// F(u) = (2/sqrt(u)) ln(sqrt(u) + sqrt(u-1)) = (2/sqrt(u)) acosh(sqrt(u))

G4double G4CMPLOPhononRate::CallenF(G4double u) {
  if (!(u > 1.)) return 0.;			// Below emission threshold
  const G4double su = std::sqrt(u);
  return 2.*std::acosh(su)/su;
}

G4double G4CMPLOPhononRate::BoseOccupation(G4double hbarOmega,
					   G4double temperature) {
  if (temperature <= 0.) return 0.;
  const G4double x = hbarOmega/(k_Boltzmann*temperature);
  return (x > 700.) ? 0. : 1./std::expm1(x);	// Avoid overflow at mK
}


// Single mode, unit angular weight

G4double G4CMPLOPhononRate::ModeRate(G4int imode, G4double Ekin) const {
  if (!theLattice || imode < 0 || imode >= theLattice->NumberOfLOModes())
    return 0.;

  const G4double hw = theLattice->GetLOEnergy(imode);
  const G4double omega = hw/hbar_Planck;
  const G4double nB = BoseOccupation(hw, theLattice->GetTemperature());

  return theLattice->GetLOAlpha(imode) * omega * (nB+1.) * CallenF(Ekin/hw);
}

G4double G4CMPLOPhononRate::TotalRate(G4double Ekin) const {
  if (!theLattice) return 0.;

  G4double rate = 0.;
  for (G4int i=0; i<theLattice->NumberOfLOModes(); i++)
    rate += ModeRate(i, Ekin);

  return rate;
}

G4double G4CMPLOPhononRate::DirectionAveragedRate(G4double Ekin) const {
  if (!theLattice) return 0.;

  G4double rate = 0.;
  for (G4int i=0; i<theLattice->NumberOfLOModes(); i++) {
    const G4double avgWeight = theLattice->IsLOModeParallel(i) ? 1./3. : 2./3.;
    rate += avgWeight * ModeRate(i, Ekin);
  }

  return rate;
}

// cos^2(theta_q) for E || c, sin^2(theta_q) for E perp c (c = lattice z)

G4double G4CMPLOPhononRate::ModeWeight(G4int imode,
				       const G4ThreeVector& qLattice) const {
  if (!theLattice || imode < 0 || imode >= theLattice->NumberOfLOModes())
    return 0.;

  const G4double q2 = qLattice.mag2();
  if (q2 <= 0.) return 0.;

  const G4double cos2 = qLattice.z()*qLattice.z()/q2;
  return theLattice->IsLOModeParallel(imode) ? cos2 : 1.-cos2;
}


// Track interface: polarons and bare carriers, kinetic energy from track

G4double G4CMPLOPhononRate::Rate(const G4Track& aTrack) const {
  if (!G4CMP::IsPolaron(aTrack) && !G4CMP::IsChargeCarrier(aTrack)) {
    G4Exception("G4CMPLOPhononRate::Rate", "LOPhonon001", EventMustBeAborted,
		("Invalid particle "+aTrack.GetDefinition()->GetParticleName()).c_str());
    return 0.;
  }

  return TotalRate(GetKineticEnergy(aTrack));
}

// Next emission threshold (an LO energy) above Eabove; 0 if none, as in
// G4CMPInterValleyRate::Threshold()

G4double G4CMPLOPhononRate::Threshold(G4double Eabove) const {
  if (!theLattice) return 0.;

  G4double next = DBL_MAX;
  for (G4int i=0; i<theLattice->NumberOfLOModes(); i++) {
    const G4double hw = theLattice->GetLOEnergy(i);
    if (hw > Eabove && hw < next) next = hw;
  }

  return (next < DBL_MAX) ? next : 0.;
}
