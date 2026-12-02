/***********************************************************************\
 * This software is licensed under the terms of the GNU General Public *
 * License version 3 or later. See G4CMP/LICENSE for the full license. *
\***********************************************************************/

/// \file library/src/G4CMPPolaronGenerationRate.cc
/// \brief Polaron generation rate from phonon downconversion.
///        Rate triggered when phonon energy exceeds optical threshold.
///        MVP: Simple tunable power-law formula.
///
/// Physics:
///   - E_threshold ≈ hbar * 2π * 25 THz (Sapphire optical phonon)
///   - Γ(E) = A * (E - E_threshold)^α  for E >= E_threshold
///   - Parameters tunable: A (prefactor), α (exponent), E_threshold

#include "G4CMPPolaronGenerationRate.hh"
#include "G4CMPDriftElectronPolaron.hh"
#include "G4CMPDriftHolePolaron.hh"
#include "G4PhysicalConstants.hh"
#include "G4SystemOfUnits.hh"
#include "G4Track.hh"
#include <cmath>

// ─── Static defaults (tunable parameters) ────────────────────────────
// Optical phonon frequency for Sapphire: ~25 THz
G4double G4CMPPolaronGenerationRate::fOpticalFrequency = 25.0e12 * hertz;
G4double G4CMPPolaronGenerationRate::fRatePrefactor = 1.0e10 * hertz;     // A [1/s]
G4double G4CMPPolaronGenerationRate::fRateExponent = 1.5;                 // α (power law)

// ─── Constructor ─────────────────────────────────────────────────────

G4CMPPolaronGenerationRate::G4CMPPolaronGenerationRate() {
  ComputeThresholdEnergy();
}

// ─── Compute threshold energy from optical frequency ──────────────────

void G4CMPPolaronGenerationRate::ComputeThresholdEnergy() {
  fEnergyThreshold = hbar_Planck * fOpticalFrequency;
}

// ─── Main rate calculation ───────────────────────────────────────────

G4double G4CMPPolaronGenerationRate::Rate(const G4Track& aTrack) const {
  // Only applies to phonons (we'll refine this based on G4CMP framework)
  // For now: accept any particle, gate on energy

  const G4double E = GetKineticEnergy(aTrack);

  // Gate on threshold
  if (E <= fEnergyThreshold) return 0.;

  // Excess energy above threshold
  const G4double E_excess = E - fEnergyThreshold;

  // Simple power-law: Γ(E) = A * (E - E_th)^α
  const G4double rate_per_second = fRatePrefactor * std::pow(E_excess / eV, fRateExponent);

  return rate_per_second * hertz;
}

// ─── Setters for tuning ──────────────────────────────────────────────

void G4CMPPolaronGenerationRate::SetOpticalFrequency(G4double freq) {
  fOpticalFrequency = freq;
  ComputeThresholdEnergy();
}

void G4CMPPolaronGenerationRate::SetRatePrefactor(G4double A) {
  fRatePrefactor = A;
}

void G4CMPPolaronGenerationRate::SetRateExponent(G4double alpha) {
  fRateExponent = alpha;
}

void G4CMPPolaronGenerationRate::SetEnergyThreshold(G4double E_th) {
  fEnergyThreshold = E_th;
}

// ─── Getters ────────────────────────────────────────────────────────

G4double G4CMPPolaronGenerationRate::GetOpticalFrequency() const {
  return fOpticalFrequency;
}

G4double G4CMPPolaronGenerationRate::GetEnergyThreshold() const {
  return fEnergyThreshold;
}

G4double G4CMPPolaronGenerationRate::GetRatePrefactor() const {
  return fRatePrefactor;
}

G4double G4CMPPolaronGenerationRate::GetRateExponent() const {
  return fRateExponent;
}
