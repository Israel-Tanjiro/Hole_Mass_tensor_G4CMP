/***********************************************************************\
 * This software is licensed under the terms of the GNU General Public *
 * License version 3 or later. See G4CMP/LICENSE for the full license. *
\***********************************************************************/

/// \file library/src/G4CMPLOPhononEmissionRate.cc
/// \brief LO phonon emission rate for polaron formation
///        Callen (1949) / Fröhlich (1954) formula at T=0

#include "G4CMPLOPhononEmissionRate.hh"
#include "G4CMPUtils.hh"
#include "G4PhysicalConstants.hh"
#include "G4SystemOfUnits.hh"
#include "G4Track.hh"
#include <cmath>

// ─── Constructor ─────────────────────────────────────────────────────

G4CMPLOPhononEmissionRate::G4CMPLOPhononEmissionRate()
  : G4CMPVScatteringRate("LOPhononEmission") {
  // Convert minimum LO frequency from meV to energy
  fMinLOEnergy = fLOFrequencies[0] * meV;
}

// ─── Main rate calculation ───────────────────────────────────────────

G4double G4CMPLOPhononEmissionRate::Rate(const G4Track& aTrack) const {
  const G4double Ekin = GetKineticEnergy(aTrack);

  // Gate: must have energy above lowest LO mode
  if (Ekin <= fMinLOEnergy) return 0.;

  // Sum over all active LO modes
  G4double totalRate = 0.;
  for (G4int i = 0; i < fNumModes; ++i) {
    totalRate += SingleModeRate(Ekin, i);
  }

  if (verboseLevel > 1) {
    G4cout << "G4CMPLOPhononEmissionRate: Ekin=" << Ekin/eV << " eV"
           << " Γ_LO=" << totalRate/hertz << " Hz" << G4endl;
  }

  return totalRate;
}

// ─── Single-mode rate calculation ────────────────────────────────────

G4double G4CMPLOPhononEmissionRate::
SingleModeRate(G4double Ekin, G4int mode_idx) const {
  const G4double hbar_omega = fLOFrequencies[mode_idx] * meV;
  const G4double alpha_F = fFroehlichCoupling[mode_idx];

  // Gate: energy must exceed this mode's frequency
  if (Ekin <= hbar_omega) return 0.;

  // Dimensionless energy ratio
  const G4double u = Ekin / hbar_omega;

  // Shape function F(u)
  const G4double F_u = ShapeFunction(u);

  // Rate: Γ(E) = π·α_F·ω·F(u)
  const G4double rate = pi * alpha_F * (hbar_omega / hbar_Planck) * F_u;

  return rate;
}

// ─── Shape function F(u) = (1/√u) * ln[(1+√(1-1/u))/(1-√(1-1/u))] ───

G4double G4CMPLOPhononEmissionRate::ShapeFunction(G4double u) const {
  // u = E / ℏω > 1 (energy ratio)

  // Limiting cases
  if (u <= 1.0) return 0.;          // No emission below threshold
  if (u < 1.001) return 1e-6;       // Avoid division by near-zero

  // Compute the logarithm: ln[(1+√(1-1/u))/(1-√(1-1/u))]
  const G4double sqrt_arg = std::sqrt(1.0 - 1.0/u);
  const G4double numerator = 1.0 + sqrt_arg;
  const G4double denominator = 1.0 - sqrt_arg;

  // Avoid log(0) or negative argument
  if (denominator <= 0. || numerator <= 0.) return 0.;

  const G4double ln_ratio = std::log(numerator / denominator);

  // Final shape: F(u) = (1/√u) * ln(...)
  const G4double F_u = (1.0 / std::sqrt(u)) * ln_ratio;

  return F_u;
}

// ─── Threshold identification ──────────────────────────────────────

G4double G4CMPLOPhononEmissionRate::Threshold(G4double Eabove) const {
  // Find next LO mode threshold above the given energy
  for (G4int i = 0; i < fNumModes; ++i) {
    G4double E_mode = fLOFrequencies[i] * meV;
    if (E_mode > Eabove) return E_mode;
  }
  return 0.;  // No threshold above Eabove
}

// ─── Accessors ──────────────────────────────────────────────────────

G4double G4CMPLOPhononEmissionRate::GetLOModeEnergy(G4int i) const {
  if (i < 0 || i >= fNumModes) return 0.;
  return fLOFrequencies[i] * meV;
}

G4double G4CMPLOPhononEmissionRate::GetLOModeCoupling(G4int i) const {
  if (i < 0 || i >= fNumModes) return 0.;
  return fFroehlichCoupling[i];
}
