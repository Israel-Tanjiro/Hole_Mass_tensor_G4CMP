/***********************************************************************\
 * This software is licensed under the terms of the GNU General Public *
 * License version 3 or later. See G4CMP/LICENSE for the full license. *
\***********************************************************************/

/// \file library/src/G4CMPBareToPolaron.cc
/// \brief Process to detect and convert bare carriers to polarons

#include "G4CMPBareToPolaron.hh"
#include "G4CMPDriftElectron.hh"
#include "G4CMPDriftHole.hh"
#include "G4CMPDriftElectronPolaron.hh"
#include "G4CMPDriftHolePolaron.hh"
#include "G4CMPTrackUtils.hh"
#include "G4CMPUtils.hh"
#include "G4DynamicParticle.hh"
#include "G4ParticleChange.hh"
#include "G4ParticleDefinition.hh"
#include "G4PhysicalConstants.hh"
#include "G4Step.hh"
#include "G4StepPoint.hh"
#include "G4SystemOfUnits.hh"
#include "G4Track.hh"
#include "G4VParticleChange.hh"
#include "G4Exception.hh"
#include <iostream>
#include <cmath>

// ─── Constructor and destructor ──────────────────────────────────────

G4CMPBareToPolaron::G4CMPBareToPolaron(const G4String& aName)
  : G4VDiscreteProcess(aName, fUserDefined),
    fThresholdEnergy(48.0 * meV),  // Lowest LO mode in Sapphire
    fElectronPolaron(nullptr),
    fHolePolaron(nullptr),
    fPolaronsFormed(0),
    verboseLevel(0) {
  // Set interaction length as discrete process only
  SetProcessSubType(901);  // Custom subtype for polaron formation
  if (verboseLevel > 0) {
    G4cout << GetProcessName() << " constructed with threshold = "
           << fThresholdEnergy/meV << " meV" << G4endl;
  }
}

G4CMPBareToPolaron::~G4CMPBareToPolaron() {
  if (verboseLevel > 0 && fPolaronsFormed > 0) {
    G4cout << GetProcessName() << " created " << fPolaronsFormed
           << " polarons" << G4endl;
  }
}

// ─── Check applicability ────────────────────────────────────────────

G4bool G4CMPBareToPolaron::IsApplicable(const G4ParticleDefinition& aPD) {
  return (aPD == *G4CMPDriftElectron::Definition() ||
          aPD == *G4CMPDriftHole::Definition());
}

// ─── Get mean free path (for G4VDiscreteProcess) ───────────────────

G4double G4CMPBareToPolaron::GetMeanFreePath(
    const G4Track& aTrack, G4double, G4ForceCondition* condition) {
  // Trigger if carrier drops below threshold energy
  const G4double Ekin = G4CMP::GetKineticEnergy(aTrack);

  if (Ekin <= fThresholdEnergy) {
    *condition = Forced;
    return 0.;  // Force immediate trigger
  }

  *condition = NotForced;
  return DBL_MAX;  // Don't trigger
}

// ─── Main process: convert bare to polaron ──────────────────────────

G4VParticleChange* G4CMPBareToPolaron::PostStepDoIt(const G4Track& aTrack,
                                                    const G4Step& aStep) {
  G4ParticleChange* pChange = new G4ParticleChange();
  pChange->Initialize(aTrack);

  // Don't do anything at boundary
  G4StepPoint* postStepPoint = aStep.GetPostStepPoint();
  if (postStepPoint->GetStepStatus() == fGeomBoundary ||
      postStepPoint->GetStepStatus() == fWorldBoundary) {
    return pChange;
  }

  // Check if conversion should occur
  const G4double Ekin = G4CMP::GetKineticEnergy(aTrack);
  if (Ekin > fThresholdEnergy) {
    return pChange;  // Not yet time for polaron formation
  }

  // Determine which type of polaron
  G4ParticleDefinition* polaronDef = nullptr;
  if (IsBareElectron(aTrack.GetParticleDefinition())) {
    polaronDef = GetElectronPolaronDefinition();
    if (verboseLevel > 0) {
      G4cout << "Bare Electron -> Electron Polaron at E_k = "
             << Ekin/meV << " meV" << G4endl;
    }
  } else if (IsBareHole(aTrack.GetParticleDefinition())) {
    // For holes: always form small polaron
    polaronDef = GetHolePolaronDefinition();
    if (verboseLevel > 0) {
      G4cout << "Bare Hole -> (Small) Hole Polaron at E_k = "
             << Ekin/meV << " meV" << G4endl;
    }
  } else {
    return pChange;
  }

  if (!polaronDef) {
    G4Exception("G4CMPBareToPolaron::PostStepDoIt", "BareToPolaron001",
                JustWarning, "Failed to get polaron definition");
    return pChange;
  }

  // IMPORTANT: Preserve momentum, not energy, during mass change
  // When mass changes, kinetic energy must be recalculated from momentum
  G4double oldMass = aTrack.GetDefinition()->GetPDGMass();
  G4double newMass = polaronDef->GetPDGMass();

  // Calculate momentum magnitude from kinetic energy and old mass
  // p^2 = 2*m*E_k (non-relativistic approximation)
  G4double pMagnitude = std::sqrt(2.0 * oldMass * Ekin);

  // Get momentum direction
  G4ThreeVector momDirection = aTrack.GetMomentumDirection();

  // Calculate new kinetic energy with new mass (conserving momentum)
  G4double newEkin = (pMagnitude * pMagnitude) / (2.0 * newMass);

  // Convert particle type by modifying the dynamic particle
  auto dynParticle = const_cast<G4DynamicParticle*>(aTrack.GetDynamicParticle());
  dynParticle->SetDefinition(polaronDef);

  // Update particle change with recalculated energy
  pChange->SetNumberOfSecondaries(0);
  pChange->ProposeMomentumDirection(momDirection);
  pChange->ProposeEnergy(newEkin);

  if (verboseLevel > 1) {
    G4cout << "  Old mass: " << oldMass/electron_mass_c2 << " m_e"
           << " | New mass: " << newMass/electron_mass_c2 << " m_e" << G4endl;
    G4cout << "  Momentum: " << pMagnitude/eV << " eV/c"
           << " | Old E_k: " << Ekin/meV << " meV"
           << " | New E_k: " << newEkin/meV << " meV" << G4endl;
  }

  fPolaronsFormed++;

  return pChange;
}

// ─── Get polaron definitions ────────────────────────────────────────

G4ParticleDefinition* G4CMPBareToPolaron::GetElectronPolaronDefinition() {
  if (!fElectronPolaron) {
    fElectronPolaron = G4CMPDriftElectronPolaron::Definition();
  }
  return fElectronPolaron;
}

G4ParticleDefinition* G4CMPBareToPolaron::GetHolePolaronDefinition() {
  if (!fHolePolaron) {
    fHolePolaron = G4CMPDriftHolePolaron::Definition();
  }
  return fHolePolaron;
}

// ─── Carrier type checks ────────────────────────────────────────────

G4bool G4CMPBareToPolaron::IsBareElectron(const G4ParticleDefinition* pd) const {
  return (pd == G4CMPDriftElectron::Definition());
}

G4bool G4CMPBareToPolaron::IsBareHole(const G4ParticleDefinition* pd) const {
  return (pd == G4CMPDriftHole::Definition());
}
