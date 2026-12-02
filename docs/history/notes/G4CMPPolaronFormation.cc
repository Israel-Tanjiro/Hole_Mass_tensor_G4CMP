/***********************************************************************\
 * Polaron Formation Process Implementation
 * Physics: mass enhancement (1 + α/6) and phonon emission
 ***********************************************************************/

#include "G4CMPPolaronFormation.hh"
#include "G4CMPDriftElectron.hh"
#include "G4CMPDriftHole.hh"
#include "G4CMPTrackUtils.hh"
#include "G4LatticeLogical.hh"
#include "G4LatticePhysical.hh"
#include "G4Track.hh"
#include "G4Step.hh"
#include "G4StepPoint.hh"
#include "G4ParticleDefinition.hh"
#include "G4PhysicalConstants.hh"
#include "G4SystemOfUnits.hh"
#include "G4VPhysicalVolume.hh"
#include <iostream>

// ══════════════════════════════════════════════════════════════════════
// CONSTRUCTOR AND DESTRUCTOR
// ══════════════════════════════════════════════════════════════════════

G4CMPPolaronFormation::G4CMPPolaronFormation(const G4String& aName)
  : G4VDiscreteProcess(aName, fUserDefined),
    fVerboseLevel(0),
    fPolaronsFormed(0) {
  
  SetProcessSubType(323);  // Unique process ID
  
  if (fVerboseLevel > 0) {
    G4cout << "\n=== G4CMPPolaronFormation Initialized ===" << G4endl;
    G4cout << "  Formation Energy (ΔE_f): " << FORMATION_ENERGY << " eV" << G4endl;
    G4cout << "  Mass Enhancement (e-): (1 + " << ALPHA_ELECTRON << "/6) = " 
           << GetMassEnhancementFactor(ALPHA_ELECTRON) << G4endl;
    G4cout << "  Mass Enhancement (h+): (1 + " << ALPHA_HOLE << "/6) = " 
           << GetMassEnhancementFactor(ALPHA_HOLE) << G4endl;
    G4cout << "=======================================\n" << G4endl;
  }
}

G4CMPPolaronFormation::~G4CMPPolaronFormation() {
  if (fVerboseLevel > 0 && fPolaronsFormed > 0) {
    G4cout << "G4CMPPolaronFormation: Total polarons formed = " 
           << fPolaronsFormed << G4endl;
  }
}

// ══════════════════════════════════════════════════════════════════════
// APPLICABILITY
// ══════════════════════════════════════════════════════════════════════

G4bool G4CMPPolaronFormation::IsApplicable(const G4ParticleDefinition& aPD) {
  // Only apply to bare electrons and holes (NOT polarons)
  return (aPD == *G4CMPDriftElectron::Definition() ||
          aPD == *G4CMPDriftHole::Definition());
}

// ══════════════════════════════════════════════════════════════════════
// INTERACTION LENGTH (force immediate conversion)
// ══════════════════════════════════════════════════════════════════════

G4double G4CMPPolaronFormation::PostStepGetPhysicalInteractionLength(
    const G4Track& aTrack,
    G4double previousStepSize,
    G4ForceCondition* condition) {
  
  // Polaron formation happens immediately (instantaneous at ~fs timescale)
  *condition = Forced;
  return 0.;
}

// ══════════════════════════════════════════════════════════════════════
// MAIN PROCESS: Form polaron (update mass + emit phonons)
// ══════════════════════════════════════════════════════════════════════

G4VParticleChange* G4CMPPolaronFormation::PostStepDoIt(const G4Track& aTrack,
                                                       const G4Step& aStep) {
  aParticleChange.Initialize(aTrack);
  
  // Don't process at volume boundaries
  G4StepPoint* postStepPoint = aStep.GetPostStepPoint();
  if (postStepPoint->GetStepStatus() == fGeomBoundary) {
    return &aParticleChange;
  }
  
  // Get carrier type
  G4bool isElectron = (aTrack.GetParticleDefinition() == 
                       G4CMPDriftElectron::Definition());
  
  if (fVerboseLevel > 1) {
    G4cout << "Polaron formation: " << (isElectron ? "Electron" : "Hole")
           << " at E_kin = " << aTrack.GetKineticEnergy()/eV << " eV" << G4endl;
  }
  
  // Step 1: Emit phonons
  EmitPolaronPhonons(aTrack, FORMATION_ENERGY);
  
  // Step 2: Update carrier mass
  // The track keeps the same particle type (electron or hole)
  // but the lattice mass tensor is updated
  UpdateCarrierMass(aTrack, isElectron);
  
  // Step 3: Update kinetic energy
  // Energy released as phonons reduces the carrier's kinetic energy
  G4int num_phonons = (G4int)(FORMATION_ENERGY * eV / (HW_LO * eV) + 0.5);
  G4double phonon_energy = num_phonons * HW_LO * eV;
  G4double E_initial = aTrack.GetKineticEnergy();
  G4double E_final = E_initial + FORMATION_ENERGY * eV - phonon_energy;
  
  // Energy loss (positive value)
  G4double energyLoss = FORMATION_ENERGY * eV - phonon_energy;
  aParticleChange.ProposeLocalEnergyDeposit(energyLoss);
  
  fPolaronsFormed++;
  
  if (fVerboseLevel > 1) {
    G4cout << "  Formation energy emitted: " << FORMATION_ENERGY << " eV" << G4endl;
    G4cout << "  Phonons emitted: " << num_phonons << G4endl;
    G4cout << "  Energy loss: " << energyLoss/eV << " eV" << G4endl;
  }
  
  return &aParticleChange;
}

// ══════════════════════════════════════════════════════════════════════
// HELPER METHODS
// ══════════════════════════════════════════════════════════════════════

G4double G4CMPPolaronFormation::GetMassEnhancementFactor(G4double alpha) const {
  // m*_polaron = m*_band × (1 + α/6)  [weak coupling limit]
  return 1.0 + alpha / 6.0;
}

void G4CMPPolaronFormation::UpdateCarrierMass(G4Track& aTrack, G4bool isElectron) {
  // Get lattice for this material
  G4LatticePhysical* lPhysical = G4CMPTrackUtils::GetLattice(aTrack);
  if (!lPhysical) {
    G4cerr << "ERROR: No lattice found in UpdateCarrierMass!" << G4endl;
    return;
  }
  
  G4LatticeLogical* lLogical = lPhysical->GetLogical();
  if (!lLogical) {
    G4cerr << "ERROR: No logical lattice found!" << G4endl;
    return;
  }
  
  G4double alpha = isElectron ? ALPHA_ELECTRON : ALPHA_HOLE;
  G4double mass_factor = GetMassEnhancementFactor(alpha);
  
  if (isElectron) {
    // For electrons: scale electron mass
    G4double m_new = lLogical->GetElectronMass() * mass_factor;
    // Note: Would need to add SetElectronMass() to G4LatticeLogical
    if (fVerboseLevel > 1) {
      G4cout << "  Electron mass: " << lLogical->GetElectronMass()/(electron_mass_c2/c_squared) 
             << " m₀ → " << m_new/(electron_mass_c2/c_squared) << " m₀" << G4endl;
    }
  } else {
    // For holes: scale hole mass tensor
    G4double m_xx = lLogical->GetHoleMass() * mass_factor;
    G4double m_yy = lLogical->GetHoleMass() * mass_factor;
    G4double m_zz = lLogical->GetHoleMass() * mass_factor;
    
    // Update the tensor
    lLogical->SetHoleMassTensor(m_xx, m_yy, m_zz);
    
    if (fVerboseLevel > 1) {
      G4cout << "  Hole mass: " << lLogical->GetHoleMass()/(electron_mass_c2/c_squared)
             << " m₀ → " << m_xx/(electron_mass_c2/c_squared) << " m₀" << G4endl;
    }
  }
}

void G4CMPPolaronFormation::EmitPolaronPhonons(G4Track& aTrack, 
                                               G4double formation_energy) {
  // Phonon emission logic
  // For now: just log (later integrate G4CMPLOPhononEmission code)
  
  G4int num_phonons = (G4int)(formation_energy / HW_LO + 0.5);
  
  if (fVerboseLevel > 2) {
    G4cout << "  Emitting " << num_phonons << " LO phonons at " 
           << HW_LO << " eV each" << G4endl;
    G4cout << "  Total phonon energy: " << num_phonons * HW_LO << " eV" << G4endl;
  }
  
  // TODO: Integrate G4CMPLOPhononEmission here to generate actual phonon tracks
}

