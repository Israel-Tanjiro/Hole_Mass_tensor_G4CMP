/***********************************************************************\
 * This software is licensed under the terms of the GNU General Public *
 * License version 3 or later. See G4CMP/LICENSE for the full license. *
\***********************************************************************/

/// \file library/src/G4CMPPolaronScattering.cc
/// \brief Implementation of G4CMPPolaronScattering process

#include "G4CMPPolaronScattering.hh"
#include "G4CMPPolaronScatteringRate.hh"
#include "G4CMPPolaronScatteringKinematics.hh"
#include "G4CMPDriftElectronPolaron.hh"
#include "G4CMPDriftHolePolaron.hh"
#include "G4CMPUtils.hh"
#include "G4ProcessType.hh"
#include "G4SystemOfUnits.hh"
#include "G4Track.hh"
#include "G4Step.hh"
#include "G4ParticleChange.hh"
#include "G4DynamicParticle.hh"
#include "Randomize.hh"
#include <cmath>

// ============================================================================
// CONSTRUCTOR AND DESTRUCTOR
// ============================================================================

G4CMPPolaronScattering::G4CMPPolaronScattering(const G4String& processName)
  : G4CMPVProcess(processName, fUserDefined),
    fScatteringRate(0),
    fKinematics(0),
    fVerboseLevel(0) {

  // Create instances of rate calculator and kinematics helper
  fScatteringRate = new G4CMPPolaronScatteringRate();
  fKinematics = new G4CMPPolaronScatteringKinematics();

  // Set process type and subtype
  SetProcessType(fUserDefined);
  SetProcessSubType(fUserDefined);

  if (fVerboseLevel > 0) {
    G4cout << "G4CMPPolaronScattering process created" << G4endl;
  }
}

G4CMPPolaronScattering::~G4CMPPolaronScattering() {
  if (fScatteringRate) delete fScatteringRate;
  if (fKinematics) delete fKinematics;
}

// ============================================================================
// APPLICABILITY
// ============================================================================

G4bool G4CMPPolaronScattering::IsApplicable(const G4ParticleDefinition& aPD) {
  /// Process applies only to electron and hole polarons
  return (G4CMP::IsElectronPolaron(&aPD) || G4CMP::IsHolePolaron(&aPD));
}

// ============================================================================
// INTERACTION LENGTH
// ============================================================================

G4double G4CMPPolaronScattering::PostStepGetPhysicalInteractionLength(
  const G4Track& track,
  G4double previousStepSize,
  G4ForceCondition* condition) {

  /// Calculate interaction length: λ = v_polaron / Γ_total
  /// where Γ_total = Γ_acoustic + Γ_optical + Γ_impurity

  *condition = NotForced;

  // Get scattering rate
  G4double gamma_total = fScatteringRate->Rate(track);

  if (gamma_total <= 0.) {
    return DBL_MAX;  // No scattering
  }

  // Polaron velocity (rough estimate; can be refined with proper calculation)
  G4double v_polaron = 1e6 * m / second;  // ~1000 km/s (increased for better mean free path)

  // Mean free path
  G4double lambda = v_polaron / gamma_total;

  // Interaction length (mean free path determines when scattering occurs)
  G4double interaction_length = -lambda * std::log(G4UniformRand());

  if (fVerboseLevel > 2) {
    G4cout << "PolaronScattering::PostStepGPIL:"
           << " Γ=" << gamma_total / (1e12 * hertz) << " THz"
           << " λ=" << lambda / micrometer << " μm"
           << " L=" << interaction_length / micrometer << " μm" << G4endl;
  }

  return interaction_length;
}

// ============================================================================
// SCATTERING PROCESS EXECUTION
// ============================================================================

G4VParticleChange* G4CMPPolaronScattering::PostStepDoIt(
  const G4Track& aTrack,
  const G4Step& aStep) {

  /// Main scattering event handler:
  /// 1. Select mechanism based on relative rates
  /// 2. Apply appropriate scattering (energy loss, angle deflection)
  /// 3. Update track

  aParticleChange.Initialize(aTrack);

  G4double Ekin = aTrack.GetKineticEnergy();

  if (Ekin <= 0.) {
    aParticleChange.ProposeTrackStatus(fStopAndKill);
    return &aParticleChange;
  }

  // Choose which scattering mechanism triggers
  G4int mechanism = fScatteringRate->ChooseScatteringMechanism(aTrack);

  if (fVerboseLevel > 1) {
    G4String mech_name = fScatteringRate->GetDominantMechanism(aTrack);
    G4cout << "PolaronScattering::PostStepDoIt:"
           << " E=" << Ekin / meV << " meV"
           << " Mechanism=" << mechanism << " (" << mech_name << ")" << G4endl;
  }

  // Apply scattering based on mechanism
  DoScatteringEvent(aTrack, aParticleChange, mechanism);

  return &aParticleChange;
}

// ============================================================================
// SCATTERING HANDLERS
// ============================================================================

void G4CMPPolaronScattering::DoScatteringEvent(
  const G4Track& aTrack,
  G4ParticleChange& aChange,
  G4int mechanism) {

  /// Route to appropriate handler based on mechanism choice
  /// 0 = acoustic (inelastic, ~1 meV loss)
  /// 1 = optical (inelastic, ~60 meV loss)
  /// 2 = impurity (elastic, no loss)

  switch (mechanism) {
    case 0:
      ApplyAcousticScattering(aTrack, aChange);
      break;
    case 1:
      ApplyOpticalScattering(aTrack, aChange);
      break;
    case 2:
      ApplyImpurityScattering(aTrack, aChange);
      break;
    default:
      // Default: apply impurity (safest choice)
      ApplyImpurityScattering(aTrack, aChange);
  }
}

void G4CMPPolaronScattering::ApplyAcousticScattering(
  const G4Track& aTrack,
  G4ParticleChange& aChange) {

  /// Acoustic phonon scattering:
  /// - Inelastic: lose ~1 meV
  /// - Small-angle deflection (forward-peaked)

  G4double E_initial = aTrack.GetKineticEnergy();
  G4double dE = fKinematics->GetAcousticEnergyLoss();

  // Check kinematic window
  if (E_initial <= dE) {
    aChange.ProposeEnergy(0.);
    aChange.ProposeTrackStatus(fStopAndKill);
    if (fVerboseLevel > 2) {
      G4cout << "  AcousticScattering: Polaron stops (E too small)" << G4endl;
    }
    return;
  }

  // Apply energy loss
  G4double E_final = E_initial - dE;
  aChange.ProposeEnergy(E_final);

  // Sample scattering angle (forward-peaked)
  G4double cosTheta = fKinematics->SampleForwardPeakedAngle(false);

  // Rotate momentum direction
  G4ThreeVector oldDir = aTrack.GetMomentumDirection();
  G4ThreeVector newDir = fKinematics->RotateDirection(oldDir, cosTheta);
  aChange.ProposeMomentumDirection(newDir);

  if (fVerboseLevel > 2) {
    G4cout << "  AcousticScattering: ΔE=" << dE / meV << " meV"
           << " cosθ=" << cosTheta << G4endl;
  }
}

void G4CMPPolaronScattering::ApplyOpticalScattering(
  const G4Track& aTrack,
  G4ParticleChange& aChange) {

  /// Optical phonon scattering:
  /// - Inelastic: lose ~59.7 meV (dominant Eu-LO2 mode)
  /// - Large-angle deflection (isotropic)

  G4double E_initial = aTrack.GetKineticEnergy();
  G4double dE = fKinematics->GetOpticalEnergyLoss();

  // Check kinematic window
  if (E_initial <= dE) {
    aChange.ProposeEnergy(0.);
    aChange.ProposeTrackStatus(fStopAndKill);
    if (fVerboseLevel > 2) {
      G4cout << "  OpticalScattering: Polaron stops (E too small)" << G4endl;
    }
    return;
  }

  // Apply energy loss
  G4double E_final = E_initial - dE;
  aChange.ProposeEnergy(E_final);

  // Sample scattering angle (isotropic)
  G4double cosTheta = fKinematics->SampleIsotropicAngle();

  // Rotate momentum direction
  G4ThreeVector oldDir = aTrack.GetMomentumDirection();
  G4ThreeVector newDir = fKinematics->RotateDirection(oldDir, cosTheta);
  aChange.ProposeMomentumDirection(newDir);

  if (fVerboseLevel > 2) {
    G4cout << "  OpticalScattering: ΔE=" << dE / meV << " meV"
           << " cosθ=" << cosTheta << G4endl;
  }
}

void G4CMPPolaronScattering::ApplyImpurityScattering(
  const G4Track& aTrack,
  G4ParticleChange& aChange) {

  /// Impurity (Coulomb) scattering:
  /// - Elastic: no energy loss
  /// - Small-angle deflection (forward-peaked Coulomb scattering)

  G4double E_initial = aTrack.GetKineticEnergy();

  // Energy unchanged (elastic)
  aChange.ProposeEnergy(E_initial);

  // Sample scattering angle (forward-peaked Coulomb)
  G4double cosTheta = fKinematics->SampleForwardPeakedAngle(true);

  // Rotate momentum direction
  G4ThreeVector oldDir = aTrack.GetMomentumDirection();
  G4ThreeVector newDir = fKinematics->RotateDirection(oldDir, cosTheta);
  aChange.ProposeMomentumDirection(newDir);

  if (fVerboseLevel > 2) {
    G4cout << "  ImpurityScattering: Elastic"
           << " cosθ=" << cosTheta << G4endl;
  }
}

// ============================================================================
// DIAGNOSTICS
// ============================================================================

void G4CMPPolaronScattering::SetVerboseLevel(G4int vb) {
  fVerboseLevel = vb;

  if (fScatteringRate) fScatteringRate->SetVerboseLevel(vb);
  if (fKinematics) fKinematics->SetVerboseLevel(vb);

  if (fVerboseLevel > 0) {
    G4cout << "G4CMPPolaronScattering::SetVerboseLevel(" << vb << ")" << G4endl;
  }
}

void G4CMPPolaronScattering::PrintInfo() {
  G4cout << "G4CMPPolaronScattering Process" << G4endl;
  G4cout << "  Mechanisms: Acoustic (Bardeen-Shockley) + Optical (Fröhlich) + Impurity (C-W)" << G4endl;
  G4cout << "  Applies to: Electron & Hole Polarons" << G4endl;
  G4cout << "  Using Mathiessen's rule: Γ_total = Γ_ac + Γ_opt + Γ_imp" << G4endl;
}
