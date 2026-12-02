/***********************************************************************\
 * This software is licensed under the terms of the GNU General Public *
 * License version 3 or later. See G4CMP/LICENSE for the full license. *
\***********************************************************************/

/// \file library/src/G4CMPLOPhononEmission.cc
/// \brief LO phonon emission cascade for polaron formation

#include "G4CMPLOPhononEmission.hh"
#include "G4CMPLOPhononEmissionRate.hh"
#include "G4CMPDriftElectron.hh"
#include "G4CMPDriftHole.hh"
#include "G4CMPSecondaryUtils.hh"
#include "G4CMPTrackUtils.hh"
#include "G4CMPUtils.hh"
#include "G4CMPConfigManager.hh"
#include "G4CMPProcessUtils.hh"
#include "G4DynamicParticle.hh"
#include "G4Event.hh"
#include "G4LatticeManager.hh"
#include "G4LatticePhysical.hh"
#include "G4ParticleChange.hh"
#include "G4PhononPolarization.hh"
#include "G4PhysicalConstants.hh"
#include "G4RandomDirection.hh"
#include "G4RunManager.hh"
#include "G4Step.hh"
#include "G4StepPoint.hh"
#include "G4SystemOfUnits.hh"
#include "G4Track.hh"
#include "G4VParticleChange.hh"
#include "Randomize.hh"
#include <iomanip>

// ─── Constructor and destructor ──────────────────────────────────────

G4CMPLOPhononEmission::G4CMPLOPhononEmission(const G4String& aName)
  : G4CMPVDriftProcess(aName, fLukeScattering) {
  UseRateModel(new G4CMPLOPhononEmissionRate());
}

G4CMPLOPhononEmission::~G4CMPLOPhononEmission() {
  if (output.is_open()) output.close();
}

// ─── Main process: cascade emission of LO phonons ────────────────────

G4VParticleChange* G4CMPLOPhononEmission::PostStepDoIt(const G4Track& aTrack,
                                                       const G4Step& aStep) {
  InitializeParticleChange(GetValleyIndex(aTrack), aTrack);

  // Don't do anything at volume boundary
  G4StepPoint* postStepPoint = aStep.GetPostStepPoint();
  if (postStepPoint->GetStepStatus() == fGeomBoundary ||
      postStepPoint->GetStepStatus() == fWorldBoundary) {
    return &aParticleChange;
  }

  if (verboseLevel > 1) {
    G4cout << GetProcessName() << "::PostStepDoIt" << G4endl;
  }

  // Open diagnostic file if needed
  if (verboseLevel && !output.is_open()) {
    output.open("LOPhononCascade.txt", std::ios::app);
    if (output.good()) {
      output << "========== LO Phonon Cascade Log ==========\n";
      output << "Time: " << __DATE__ << " " << __TIME__ << "\n";
      output << "=========================================\n\n";
    }
  }

  // Get kinetic energy
  const G4double Ekin = GetKineticEnergy(aTrack);

  // Gate: must have energy for LO emission
  auto* rateModel = dynamic_cast<G4CMPLOPhononEmissionRate*>(
      const_cast<G4CMPVScatteringRate*>(GetRateModel()));
  if (!rateModel || !rateModel->CanEmitLO(Ekin)) {
    return &aParticleChange;
  }

  // Sample LO phonon energy (weighted by coupling constants)
  G4double E_LO = SampleLOPhononEnergy(Ekin);
  if (E_LO <= 0.) return &aParticleChange;

  // Recoil energy of carrier
  G4double E_recoil = Ekin - E_LO;

  // Sample isotropic LO phonon direction
  G4ThreeVector dir_LO = SampleLOPhononDirection();

  // Create acoustic phonon secondary from LO energy
  G4Track* phonon = CreateAcousticPhonon(aTrack, E_LO, dir_LO);

  if (!phonon) {
    // If phonon not created, deposit energy
    aParticleChange.ProposeNonIonizingEnergyDeposit(E_LO);
  } else {
    // Set secondary weight
    G4double weight = G4CMP::ChoosePhononWeight(
        G4CMPConfigManager::GetLukeSampling());
    if (weight > 0.) {
      phonon->SetWeight(aTrack.GetWeight() * weight);
      aParticleChange.SetNumberOfSecondaries(1);
      aParticleChange.AddSecondary(phonon);
      aParticleChange.SetSecondaryWeightByProcess(true);
    }
  }

  // Log event
  LogCascadeEvent(aTrack, E_LO, E_recoil);

  // Update carrier (momentum direction + kinetic energy)
  // For now, assume carrier stays in same direction (isotropic approximation)
  // Get mass from lattice
  const G4LatticePhysical* lat = GetLatticePhysical(aTrack);
  G4double mass = IsElectron() ? lat->GetElectronMass() : lat->GetHoleConductivityMass();

  G4ThreeVector p_recoil = GetLocalMomentum(aTrack).unit() *
                           std::sqrt(2.0 * mass * E_recoil);

  RotateToGlobalDirection(p_recoil);
  FillParticleChange(GetValleyIndex(aTrack), E_recoil, p_recoil);

  ClearNumberOfInteractionLengthLeft();
  return &aParticleChange;
}

// ─── Sample LO phonon energy ─────────────────────────────────────────

G4double G4CMPLOPhononEmission::SampleLOPhononEnergy(G4double Ekin) const {
  auto* rateModel = dynamic_cast<G4CMPLOPhononEmissionRate*>(
      const_cast<G4CMPVScatteringRate*>(GetRateModel()));
  if (!rateModel) return 0.;

  // Sample uniformly from available LO modes
  // TODO: Weight by coupling constants for proper sampling
  G4int nModes = rateModel->GetNumLOModes();
  G4int iMode = (G4int)(G4UniformRand() * nModes);
  if (iMode >= nModes) iMode = nModes - 1;

  // Get this mode's energy
  G4double E_LO = rateModel->GetLOModeEnergy(iMode);

  // Check if carrier has enough energy
  if (Ekin > E_LO) {
    return E_LO;
  }

  return 0.;
}

// ─── Sample isotropic phonon direction ───────────────────────────────

G4ThreeVector G4CMPLOPhononEmission::SampleLOPhononDirection() const {
  return G4RandomDirection();
}

// ─── Create acoustic phonon from LO energy ──────────────────────────

G4Track* G4CMPLOPhononEmission::CreateAcousticPhonon(const G4Track& aTrack,
                                                     G4double E_LO,
                                                     const G4ThreeVector& direction) {
  // Get lattice for phonon polarization
  auto lattice = G4LatticeManager::GetLatticeManager()->
                 GetLattice(aTrack.GetTouchable()->GetVolume());
  if (!lattice) return nullptr;

  // Choose acoustic polarization based on DOS (L, ST, FT)
  // Using the natural DOS distribution from G4PhononScattering
  G4int mode = G4CMP::ChoosePhononPolarization(lattice->GetLDOS(),
                                                lattice->GetSTDOS(),
                                                lattice->GetFTDOS());

  // Create the phonon track
  G4Track* phonon = G4CMP::CreatePhonon(aTrack, mode,
                                        GetGlobalDirection(direction),
                                        E_LO,
                                        aTrack.GetGlobalTime(),
                                        aTrack.GetPosition());

  return phonon;
}

// ─── Log cascade event ───────────────────────────────────────────────

void G4CMPLOPhononEmission::LogCascadeEvent(const G4Track& aTrack,
                                            G4double E_LO,
                                            G4double E_recoil) {
  if (!output.good()) return;

  static int event_num = 0;
  event_num++;

  output << std::string(50, '-') << "\n";
  output << "Event #" << event_num << "\n";
  output << std::string(50, '-') << "\n\n";

  output << "[CARRIER BEFORE]\n";
  output << std::scientific << std::setprecision(6);
  output << "  Type:     " << aTrack.GetDefinition()->GetParticleName() << "\n";
  output << "  Energy:   " << GetKineticEnergy(aTrack)/eV << " eV\n";
  output << "  Position: " << aTrack.GetPosition()/mm << " mm\n";

  output << "\n[LO PHONON EMITTED]\n";
  output << "  Energy:   " << E_LO/eV << " eV\n";

  output << "\n[CARRIER AFTER]\n";
  output << "  Energy:   " << E_recoil/eV << " eV\n";

  output << "\n[ENERGY CONSERVATION]\n";
  output << std::fixed << std::setprecision(9);
  output << "  Initial:  " << GetKineticEnergy(aTrack)/eV << " eV\n";
  output << "  Final:    " << (E_LO + E_recoil)/eV << " eV\n";
  output << "  Diff:     " << ((E_LO + E_recoil) - GetKineticEnergy(aTrack))/eV
          << " eV\n\n";

  output.flush();
}

// ─── Applicability ──────────────────────────────────────────────────

G4bool G4CMPLOPhononEmission::IsApplicable(const G4ParticleDefinition& aPD) {
  return (aPD == *G4CMPDriftElectron::Definition() ||
          aPD == *G4CMPDriftHole::Definition());
}

// ─── Verbose level ──────────────────────────────────────────────────

void G4CMPLOPhononEmission::SetVerboseLevel(G4int vb) {
  verboseLevel = vb;
  if (GetRateModel()) GetRateModel()->SetVerboseLevel(vb);
}
