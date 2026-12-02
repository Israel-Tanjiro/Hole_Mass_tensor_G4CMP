/***********************************************************************\
 * This software is licensed under the terms of the GNU General Public *
 * License version 3 or later. See G4CMP/LICENSE for the full license. *
\***********************************************************************/

/// \file library/src/G4PhononPolaronGeneration.cc
/// \brief Geant4 process wrapper for polaron generation from phonon downconversion.
///        Dispatches to G4CMPPolaronGeneration for kinematics and
///        G4CMPPolaronGenerationRate for rate calculation.

#include "G4PhononPolaronGeneration.hh"
#include "G4CMPPolaronGeneration.hh"
#include "G4CMPPolaronGenerationRate.hh"
#include "G4Step.hh"
#include "G4Track.hh"
#include "G4VParticleChange.hh"
#include "G4PhysicalConstants.hh"
#include "G4SystemOfUnits.hh"

// ─── Constructor and destructor ─────────────────────────────────────

G4PhononPolaronGeneration::G4PhononPolaronGeneration(const G4String& aName)
  : G4VPhononProcess(aName, fPhononDownconversion),
    polaronGeneration(new G4CMPPolaronGeneration(this)) {
  UseRateModel(new G4CMPPolaronGenerationRate);
}

G4PhononPolaronGeneration::~G4PhononPolaronGeneration() {
  delete polaronGeneration;
}

// ─── Load data for track ────────────────────────────────────────────

void G4PhononPolaronGeneration::
LoadDataForTrack(const G4Track* track, const G4bool overrideMomentumReset) {
  G4CMPProcessUtils::LoadDataForTrack(track, overrideMomentumReset);
  polaronGeneration->LoadDataForTrack(track, overrideMomentumReset);
}

// ─── Set verbose level ──────────────────────────────────────────────

void G4PhononPolaronGeneration::SetVerboseLevel(G4int vb) {
  verboseLevel = vb;
  polaronGeneration->SetVerboseLevel(vb);
}

// ─── Main entry point ──────────────────────────────────────────────

G4VParticleChange*
G4PhononPolaronGeneration::PostStepDoIt(const G4Track& aTrack,
                                        const G4Step& aStep) {
  aParticleChange.Initialize(aTrack);

  // Don't fire at boundaries
  G4StepPoint* postStep = aStep.GetPostStepPoint();
  if (postStep->GetStepStatus() == fGeomBoundary ||
      postStep->GetStepStatus() == fWorldBoundary) {
    return &aParticleChange;
  }

  if (verboseLevel) {
    G4cout << GetProcessName() << "::PostStepDoIt"
           << "  E=" << aTrack.GetKineticEnergy()/eV << " eV" << G4endl;
  }

  // Dispatch to kinematics utility
  polaronGeneration->DoGeneration(aTrack, aStep, aParticleChange);
  return &aParticleChange;
}

// ─── Applicability check ────────────────────────────────────────────

G4bool G4PhononPolaronGeneration::IsApplicable(const G4ParticleDefinition& aPD) {
  // Accept any particle; rate model gates on energy threshold
  return G4VPhononProcess::IsApplicable(aPD);
}
