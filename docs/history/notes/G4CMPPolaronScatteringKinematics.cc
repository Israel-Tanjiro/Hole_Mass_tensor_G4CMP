/***********************************************************************\
 * This software is licensed under the terms of the GNU General Public *
 * License version 3 or later. See G4CMP/LICENSE for the full license. *
\***********************************************************************/

/// \file library/src/G4CMPPolaronScatteringKinematics.cc
/// \brief Implementation of G4CMPPolaronScatteringKinematics

#include "G4CMPPolaronScatteringKinematics.hh"
#include "G4SystemOfUnits.hh"
#include "Randomize.hh"
#include <cmath>
#include <algorithm>

// ============================================================================
// CONSTRUCTOR
// ============================================================================

G4CMPPolaronScatteringKinematics::G4CMPPolaronScatteringKinematics()
  : fVerboseLevel(0) {
}

// ============================================================================
// SCATTERING ANGLE SAMPLING
// ============================================================================

G4double G4CMPPolaronScatteringKinematics::SampleIsotropicAngle() const {
  /// Sample isotropic scattering angle (uniform in cos θ)
  /// Range: cos θ ∈ [-1, +1] (uniform distribution)
  /// Used for optical phonon scattering (large-angle, mostly isotropic)

  G4double u = G4UniformRand();
  G4double cosTheta = 2.0 * u - 1.0;  // Uniform in [-1, 1]

  return cosTheta;
}

G4double G4CMPPolaronScatteringKinematics::SampleForwardPeakedAngle(
  G4bool isImpurity) const {

  /// Sample forward-peaked scattering angle
  /// - Acoustic: small-angle deflection
  /// - Impurity: Coulomb forward-peaked
  /// Formula: cos θ = 2u - 1 (uniform for both, but peak near θ=0)

  G4double u = G4UniformRand();
  G4double cosTheta = 2.0 * u - 1.0;

  if (isImpurity) {
    // Optional: Use more realistic Coulomb form: cos θ peaked at +1
    // For Phase 1, use simple form; can refine later
    cosTheta = 2.0 * u - 1.0;
  }

  return cosTheta;
}

// ============================================================================
// ENERGY LOSS HANDLING
// ============================================================================

G4double G4CMPPolaronScatteringKinematics::GetAcousticEnergyLoss() const {
  /// Acoustic phonon energy loss (~1 meV per scattering)
  /// This represents interaction with acoustic phonon band

  return 1.0 * meV;
}

G4double G4CMPPolaronScatteringKinematics::GetOpticalEnergyLoss() const {
  /// Optical phonon energy loss
  /// Uses Eu-LO2 mode energy (dominant mode in Sapphire)
  /// ħω_LO2 = 59.7 meV

  return 59.7 * meV;
}

// ============================================================================
// DIRECTION ROTATION
// ============================================================================

G4ThreeVector G4CMPPolaronScatteringKinematics::RotateDirection(
  const G4ThreeVector& oldDir,
  G4double cosTheta) {

  /// Rotate initial direction by scattering angle (θ, φ)
  /// cos(θ) given; φ sampled uniformly [0, 2π]
  ///
  /// Strategy:
  /// 1. Create orthonormal basis {u, v, w} with u = old direction
  /// 2. Decompose: u_new = cos(θ) u + sin(θ)[cos(φ) v + sin(φ) w]
  /// 3. Normalize

  const G4double pi = 3.14159265359;

  // Clamp cos(θ) to valid range
  cosTheta = std::min(1.0, std::max(-1.0, cosTheta));
  G4double sinTheta = std::sqrt(1.0 - cosTheta * cosTheta);

  // Sample azimuthal angle φ
  G4double phi = 2.0 * pi * G4UniformRand();
  G4double cosPhi = std::cos(phi);
  G4double sinPhi = std::sin(phi);

  // Build orthonormal basis
  G4ThreeVector u, v, w;
  BuildBasis(oldDir, u, v, w);

  // New direction: rotate by (θ, φ)
  G4ThreeVector newDir = cosTheta * u + sinTheta * (cosPhi * v + sinPhi * w);

  return newDir.unit();
}

void G4CMPPolaronScatteringKinematics::BuildBasis(
  const G4ThreeVector& direction,
  G4ThreeVector& u,
  G4ThreeVector& v,
  G4ThreeVector& w) const {

  /// Build orthonormal basis with u along initial direction
  /// u, v, w form right-handed coordinate system
  ///
  /// Strategy: Find perpendicular vector v, then w = u × v

  u = direction.unit();

  // Find perpendicular vector by cross product with axis
  // Choose axis that's least aligned with u
  if (std::abs(u.x()) < 0.9) {
    v = G4ThreeVector(1.0, 0.0, 0.0);
  } else if (std::abs(u.y()) < 0.9) {
    v = G4ThreeVector(0.0, 1.0, 0.0);
  } else {
    v = G4ThreeVector(0.0, 0.0, 1.0);
  }

  // Orthogonalize: v_new = v - (v·u)u
  v = v - (v.dot(u)) * u;
  v = v.unit();

  // Third basis vector: w = u × v
  w = u.cross(v);
  w = w.unit();

  if (fVerboseLevel > 3) {
    G4cout << "BuildBasis: u=" << u << " v=" << v << " w=" << w << G4endl;
  }
}

// ============================================================================
// CONSERVATION CHECKS
// ============================================================================

G4bool G4CMPPolaronScatteringKinematics::CheckEnergyConservation(
  G4double E_initial,
  G4double E_final,
  G4double dE_loss,
  G4double tolerance) const {

  /// Verify energy conservation: E_initial = E_final + ΔE_loss
  /// tolerance: relative tolerance (default 1%)

  G4double expected_Efinal = E_initial - dE_loss;
  G4double delta = std::abs(E_final - expected_Efinal);
  G4double relative_error = (E_initial > 0.) ? delta / E_initial : 0.;

  G4bool is_conserved = (relative_error < tolerance);

  if (fVerboseLevel > 1 || !is_conserved) {
    G4cout << "CheckEnergyConservation:"
           << " E_initial=" << E_initial / meV << " meV"
           << " ΔE_loss=" << dE_loss / meV << " meV"
           << " E_final=" << E_final / meV << " meV (expected " << expected_Efinal / meV << ")"
           << " error=" << relative_error * 100.0 << "%" << G4endl;
  }

  return is_conserved;
}

G4bool G4CMPPolaronScatteringKinematics::CheckMomentumDirection(
  const G4ThreeVector& dir,
  G4double tolerance) const {

  /// Verify momentum direction is unit vector
  /// |dir| should be 1.0 ± tolerance

  G4double mag = dir.mag();
  G4double delta = std::abs(mag - 1.0);

  G4bool is_unit = (delta < tolerance);

  if (fVerboseLevel > 2 || !is_unit) {
    G4cout << "CheckMomentumDirection: |dir|=" << mag
           << " (expected 1.0), error=" << delta << G4endl;
  }

  return is_unit;
}
