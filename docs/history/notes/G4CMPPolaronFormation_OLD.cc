/***********************************************************************\
 * Polaron Formation Process Implementation
 * Physics: mass enhancement (1 + α/6) and phonon emission
 ***********************************************************************/
#include "G4CMPPolaronFormation.hh"
#include "G4CMPDriftElectron.hh"
#include "G4CMPDriftHole.hh"
#include "G4LatticeLogical.hh"
#include "G4Track.hh"
#include "G4Step.hh"
#include "G4StepPoint.hh"
#include "G4ParticleDefinition.hh"
#include "G4PhysicalConstants.hh"
#include "G4SystemOfUnits.hh"
#include "G4LatticePhysical.hh"  // ← ADD THIS if missing
#include <iostream>
#include "G4LatticeManager.hh"
#include "G4CMPSecondaryUtils.hh"
#include "G4RandomDirection.hh"
#include "G4CMPConfigManager.hh"
#include "G4CMPProcessUtils.hh"
#include "G4LatticeManager.hh"

// ══════════════════════════════════════════════════════════════════════
// STATIC MEMBER INITIALIZATION
// ══════════════════════════════════════════════════════════════════════

G4double G4CMPPolaronFormation::ALPHA_ELECTRON = 1.2;
G4double G4CMPPolaronFormation::ALPHA_HOLE = 1.2;
G4double G4CMPPolaronFormation::FORMATION_ENERGY = 0.12;
G4double G4CMPPolaronFormation::HW_LO = 0.060;

// ══════════════════════════════════════════════════════════════════════
// CONSTRUCTOR AND DESTRUCTOR
// ══════════════════════════════════════════════════════════════════════

G4CMPPolaronFormation::G4CMPPolaronFormation(const G4String& aName)
  : G4VDiscreteProcess(aName, fUserDefined),
    fVerboseLevel(0),
    fPolaronsFormed(0), 
    fLattice(nullptr) {
  
  SetProcessSubType(323);  // Unique process ID
  
  if (verboseLevel > 0) {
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
  if (verboseLevel > 0 && fPolaronsFormed > 0) {
    G4cout << "G4CMPPolaronFormation: Total polarons formed = " 
           << fPolaronsFormed << G4endl;
  }
}

// ══════════════════════════════════════════════════════════════════════
// APPLICABILITY
// ══════════════════════════════════════════════════════════════════════

G4bool G4CMPPolaronFormation::IsApplicable(const G4ParticleDefinition& aPD) {
  // Only apply to bare electrons and holes
  return (aPD == *G4CMPDriftElectron::Definition() ||
          aPD == *G4CMPDriftHole::Definition());
}

// ══════════════════════════════════════════════════════════════════════
// MEAN FREE PATH (force immediate conversion)
// ══════════════════════════════════════════════════════════════════════
G4double G4CMPPolaronFormation::GetMeanFreePath(
    const G4Track& aTrack,
    G4double previousStepSize,
    G4ForceCondition* condition) {
  
  // Track ID to remember which carriers already formed polarons
  static std::set<G4int> polaronFormed;
  
  G4int trackID = aTrack.GetTrackID();
  
  if (polaronFormed.count(trackID)) {
    // Already formed - don't trigger again
    *condition = NotForced;
    return DBL_MAX;
  }
  
  // First interaction - trigger immediately
  polaronFormed.insert(trackID);
  *condition = Forced;
  return 0.;
}
// ══════════════════════════════════════════════════════════════════════
// MAIN PROCESS: Form polaron (update mass + emit phonons)
// ══════════════════════════════════════════════════════════════════════

G4VParticleChange* G4CMPPolaronFormation::PostStepDoIt(const G4Track& aTrack,
                                                       const G4Step& aStep) {
  // Get initial kinetic energy
  G4double initialKinE = aTrack.GetKineticEnergy();
  G4cout << "\n[PolaronFormation::PostStepDoIt] START" << G4endl;
  G4cout << "  Track ID: " << aTrack.GetTrackID() << G4endl;
  G4cout << "  Initial KinE: " << initialKinE/eV << " eV" << G4endl;
  G4cout << "  Particle: " << aTrack.GetParticleDefinition()->GetParticleName() << G4endl;
  
  // Initialize with track - this preserves kinetic energy
  aParticleChange.Initialize(aTrack);
  
  // Don't process at volume boundaries
  G4StepPoint* postStepPoint = aStep.GetPostStepPoint();
  if (postStepPoint->GetStepStatus() == fGeomBoundary) {
    G4cout << "  [At boundary - returning without changes]" << G4endl;
    return &aParticleChange;
  }
  
  G4bool isElectron = (aTrack.GetParticleDefinition() == 
                       G4CMPDriftElectron::Definition());
  
  G4cout << "Polaron formation: " << (isElectron ? "Electron" : "Hole")
         << " at E_kin = " << aTrack.GetKineticEnergy()/eV << " eV" << G4endl;
  
  // Update carrier mass
  UpdateCarrierMass(aTrack, isElectron);
  
  // Emit phonons
  EmitPolaronPhonons(aTrack, FORMATION_ENERGY);
  
  fPolaronsFormed++;
  
  G4cout << "  Final KinE (preserved): " << initialKinE/eV << " eV" << G4endl;
  G4cout << "[PolaronFormation::PostStepDoIt] END\n" << G4endl;
  
  return &aParticleChange;
}
// ══════════════════════════════════════════════════════════════════════
// HELPER METHODS
// ══════════════════════════════════════════════════════════════════════

G4double G4CMPPolaronFormation::GetMassEnhancementFactor(G4double alpha) const {
  // m*_polaron = m*_band × (1 + α/6)  [weak coupling limit]
  return 1.0 + alpha / 6.0;
}

void G4CMPPolaronFormation::UpdateCarrierMass(const G4Track& aTrack, 
                                              G4bool isElectron) const {
  G4VPhysicalVolume* volume = aTrack.GetVolume();
  if (!volume) return;
  
  G4LatticePhysical* lattice = G4LatticeManager::GetLatticeManager()->GetLattice(volume);
  if (!lattice) {
    if (verboseLevel > 0) {
      G4cerr << "WARNING: No lattice found!" << G4endl;
    }
    return;
  }
  
  G4double alpha = isElectron ? ALPHA_ELECTRON : ALPHA_HOLE;
  G4double mass_factor = GetMassEnhancementFactor(alpha);
  
  if (isElectron) {
    G4double m_bare = lattice->GetElectronMass();
    G4double m_enhanced = m_bare * mass_factor;
    
    G4cout << "\n=== POLARON MASS CHANGE (ELECTRON) ===" << G4endl;
    G4cout << "  Bare mass:     " << m_bare / electron_mass_c2 << " m₀" << G4endl;
    G4cout << "  Enhanced mass: " << m_enhanced / electron_mass_c2 << " m₀" << G4endl;
    G4cout << "  Factor:        " << mass_factor << G4endl;
    G4cout << "=====================================\n" << G4endl;
    // TODO: Apply mass enhancement to electron transport
  } else {
    G4double m_bare = lattice->GetHoleMass();
    G4double m_enhanced = m_bare * mass_factor;
    
    G4cout << "\n=== POLARON MASS CHANGE (HOLE) ===" << G4endl;
    G4cout << "  Bare mass:     " << m_bare / electron_mass_c2 << " m₀" << G4endl;
    G4cout << "  Enhanced mass: " << m_enhanced / electron_mass_c2 << " m₀" << G4endl;
    G4cout << "  Factor:        " << mass_factor << G4endl;
    G4cout << "==================================\n" << G4endl;
    // TODO: Apply mass enhancement to hole transport
  }
}

//////////////
void G4CMPPolaronFormation::EmitPolaronPhonons(const G4Track& aTrack,
                                                G4double formation_energy) {
  G4int num_phonons = (G4int)(formation_energy / HW_LO + 0.5);
  
  G4cout << "\n=== PHONON EMISSION ===" << G4endl;
  G4cout << "  Formation energy: " << formation_energy << " eV" << G4endl;
  G4cout << "  Number of LO phonons: " << num_phonons << G4endl;
  
  if (num_phonons <= 0) {
    G4cout << "=======================\n" << G4endl;
    return;
  }
  
  // Get lattice for phonon polarization
  G4LatticePhysical* lattice = G4LatticeManager::GetLatticeManager()->
                               GetLattice(aTrack.GetTouchable()->GetVolume());
  if (!lattice) {
    G4cout << "  [ERROR: No lattice]" << G4endl;
    return;
  }
  
  // Emit each LO phonon with mode distribution based on DOS
  for (int i = 0; i < num_phonons; i++) {
    G4ThreeVector direction = G4RandomDirection();
    G4double phonon_energy = HW_LO * eV;
    
    // Choose mode (0=Long, 1=Trans Fast, 2=Trans Slow) based on DOS
    // This matches the distribution used in phonon scattering
    G4double rand = G4UniformRand();
    G4double LDOS = lattice->GetLDOS();
    G4double STDOS = lattice->GetSTDOS();
    G4double FTDOS = lattice->GetFTDOS();
    G4double total_DOS = LDOS + STDOS + FTDOS;
    
    G4int mode = 0;  // default Long
    if (total_DOS > 0) {
      G4double p_long = LDOS / total_DOS;
      G4double p_st = STDOS / total_DOS;
      
      if (rand < p_long) {
        mode = 0;  // Long
      } else if (rand < p_long + p_st) {
        mode = 1;  // Trans Slow
      } else {
        mode = 2;  // Trans Fast
      }
    }
    
    // Create phonon
    G4Track* phonon = G4CMP::CreatePhonon(aTrack, 
                                          mode,
                                          direction,
                                          phonon_energy,
                                          aTrack.GetGlobalTime(),
                                          aTrack.GetPosition());
    
    if (phonon) {
      aParticleChange.AddSecondary(phonon);
      
      G4String mode_name[] = {"Long", "TransSlow", "TransFast"};
      G4cout << "  Phonon " << i+1 << ": E = " << HW_LO << " eV, "
             << "mode = " << mode_name[mode] << G4endl;
    }
  }
  
  G4cout << "  [" << num_phonons << " LO phonons emitted]" << G4endl;
  G4cout << "=======================\n" << G4endl;
}