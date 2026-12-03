/***********************************************************************\
 * This software is licensed under the terms of the GNU General Public *
 * License version 3 or later. See G4CMP/LICENSE for the full license. *
\***********************************************************************/

/// \file library/src/G4CMPBareToPolaron.cc
/// \brief Convert bare charge carriers to polarons in polar crystals.
///	See header for the physics and energy bookkeeping.
//
// 20261202  I. Hernandez -- New process (piece 4 of the polaron chain).
// 20261202  I. Hernandez -- Polaron mass from lattice 'polaronMass_e'.
// 20261202  I. Hernandez -- 1e-6 relative tolerance on electron threshold.
// 20261202  I. Hernandez -- Declare all secondaries before adding them
//		(Geant4 10.7 has a fixed-size secondary buffer).
// 20261202  I. Hernandez -- Holes self-trap only if /g4cmp/holeSelfTrapping.

#include "G4CMPBareToPolaron.hh"
#include "G4CMPConfigManager.hh"
#include "G4CMPDriftElectronPolaron.hh"
#include "G4CMPDriftHolePolaron.hh"
#include "G4CMPEnergyPartition.hh"
#include "G4CMPProcessSubType.hh"
#include "G4CMPUtils.hh"
#include "G4DynamicParticle.hh"
#include "G4ExceptionSeverity.hh"
#include "G4LatticeManager.hh"
#include "G4LatticePhysical.hh"
#include "G4PhysicalConstants.hh"
#include "G4Step.hh"
#include "G4SystemOfUnits.hh"
#include "G4Track.hh"
#include "G4VParticleChange.hh"
#include <cfloat>
#include <vector>
#include <cmath>


G4CMPBareToPolaron::G4CMPBareToPolaron(const G4String& name)
  : G4CMPVDriftProcess(name, fBareToPolaron),
    partitioner(new G4CMPEnergyPartition) {
  partitioner->UseDownsampling(false);		// Apply preset scaling factors
}

G4CMPBareToPolaron::~G4CMPBareToPolaron() {
  delete partitioner;
}


// Bare carriers only; polarons are the products

G4bool G4CMPBareToPolaron::IsApplicable(const G4ParticleDefinition& aPD) {
  return G4CMP::IsChargeCarrier(aPD);
}


// Polar lattice: one with LO modes

G4bool G4CMPBareToPolaron::IsPolarLattice() const {
  return (theLattice && theLattice->NumberOfLOModes() > 0);
}

G4double G4CMPBareToPolaron::ElectronThreshold() const {
  if (!IsPolarLattice()) return DBL_MAX;

  G4double emin = DBL_MAX;
  for (G4int i=0; i<theLattice->NumberOfLOModes(); i++)
    emin = std::min(emin, theLattice->GetLOEnergy(i));

  return emin;
}

// E' = sqrt(p^2 + (mc2)^2) - mc2, written without cancellation

G4double G4CMPBareToPolaron::PolaronEnergy(G4double pmag, G4double massc2) {
  const G4double p2 = pmag*pmag;
  return p2/(std::sqrt(p2 + massc2*massc2) + massc2);
}


// Step length: zero when conversion is due, otherwise never.  Draws no
// random numbers, so adding this process leaves other lattices unchanged.

G4double G4CMPBareToPolaron::
PostStepGetPhysicalInteractionLength(const G4Track& track, G4double,
				     G4ForceCondition* condition) {
  *condition = NotForced;
  return ConversionDue(track) ? 0. : DBL_MAX;
}

G4double G4CMPBareToPolaron::GetMeanFreePath(const G4Track&, G4double,
					     G4ForceCondition* condition) {
  *condition = NotForced;
  return DBL_MAX;			// Not used; see PostStepGPIL above
}

G4bool G4CMPBareToPolaron::ConversionDue(const G4Track& track) {
  // Lattice may change at volume boundaries; reload if needed
  const G4LatticePhysical* lat =
    G4LatticeManager::GetLatticeManager()->GetLattice(track.GetVolume());
  if (!lat) return false;
  if (lat != theLattice) LoadDataForTrack(&track);

  if (!IsPolarLattice()) return false;

  if (G4CMP::IsHole(track))		// Self-traps at creation, unless disabled
    return G4CMPConfigManager::HoleSelfTrapping();

  // End of LO cascade.  Relative tolerance 1e-6 (48 neV): mode-energy coincidences
  // (e.g. 111.3 - 63.3 = 48.0 meV) leave E at the threshold within
  // accumulated rounding (~1e-9 after ~80 emissions), where the 48 meV
  // emission rate ~ 2 sqrt(u-1) vanishes
  if (G4CMP::IsElectron(track))
    return (GetKineticEnergy(track) < ElectronThreshold()*(1.+1e-6));

  return false;
}


// Replace bare carrier by polaron

G4VParticleChange*
G4CMPBareToPolaron::PostStepDoIt(const G4Track& aTrack, const G4Step&) {
  aParticleChange.Initialize(aTrack);

  if (IsElectron()) ConvertElectron(aTrack);
  else if (IsHole()) ConvertHole(aTrack);

  aParticleChange.ProposeEnergy(0.);
  aParticleChange.ProposeTrackStatus(fStopAndKill);

  ClearNumberOfInteractionLengthLeft();
  return &aParticleChange;
}

// Electron: keep momentum, E' = p^2/2m_p, deposit E_bare - E' locally

void G4CMPBareToPolaron::ConvertElectron(const G4Track& aTrack) {
  G4ParticleDefinition* pd = G4CMPDriftElectronPolaron::Definition();

  const G4double Ebare = GetKineticEnergy(aTrack);
  const G4ThreeVector p = aTrack.GetMomentum();	// Isotropic Gamma: hbar k
  const G4double mpc2 = PolaronMassC2();
  G4double Epol = PolaronEnergy(p.mag(), mpc2);
  G4double dE = Ebare - Epol;

  if (dE < 0.) {			// Polaron lighter than band: conserve E
    G4ExceptionDescription msg;
    msg << "Polaron energy " << Epol/eV << " eV exceeds bare energy "
	<< Ebare/eV << " eV (polaron mass below band mass?); using E_bare";
    G4Exception("G4CMPBareToPolaron::ConvertElectron", "Polaron001",
		JustWarning, msg);
    Epol = Ebare; dE = 0.;
  }

  if (verboseLevel>1) {
    G4cout << GetProcessName() << ": e- -> e-polaron, E_bare " << Ebare/eV
	   << " eV, E_pol " << Epol/eV << " eV, local " << dE/eV << " eV"
	   << G4endl;
  }

  aParticleChange.SetNumberOfSecondaries(1);
  AddPolaron(aTrack, pd, p.unit(), Epol, mpc2);
  if (dE > 0.) aParticleChange.ProposeNonIonizingEnergyDeposit(dE);
}

// Electron polaron mass (times c^2): lattice value, else particle default

G4double G4CMPBareToPolaron::PolaronMassC2() const {
  const G4double mp = theLattice ? theLattice->GetElectronPolaronMass() : 0.;
  return (mp > 0.) ? mp*c_squared
    : G4CMPDriftElectronPolaron::Definition()->GetPDGMass();
}

// Hole: self-trapped polaron at rest; kinetic + self-trapping energy to
// phonons (or local deposit)

void G4CMPBareToPolaron::ConvertHole(const G4Track& aTrack) {
  const G4double Ekin = GetKineticEnergy(aTrack);
  const G4double Etrap = theLattice->GetHoleSelfTrapEnergy();
  const G4double Erel = Ekin + Etrap;

  if (verboseLevel>1) {
    G4cout << GetProcessName() << ": h+ self-traps, Ekin " << Ekin/eV
	   << " eV + E_ST " << Etrap/eV << " eV -> "
	   << (G4CMPConfigManager::HoleEnergyToPhonons() ? "phonons" : "local")
	   << G4endl;
  }

  // Phonons first into a local list, so the buffer can be sized for
  // phonons + polaron (Geant4 10.7 drops secondaries beyond the size set)
  std::vector<G4Track*> phonons;
  if (Erel > 0. && G4CMPConfigManager::HoleEnergyToPhonons()) {
    *(G4CMPProcessUtils*)partitioner = *(G4CMPProcessUtils*)this;
    partitioner->SetVerboseLevel(verboseLevel);
    partitioner->UseVolume(aTrack.GetVolume());

    partitioner->ComputePhononSampling(Erel);
    partitioner->DoPartition(0., Erel);
    partitioner->GetSecondaries(phonons, aParticleChange.GetWeight());
  }

  if (Erel > 0. && phonons.empty())
    aParticleChange.ProposeNonIonizingEnergyDeposit(Erel);

  aParticleChange.SetNumberOfSecondaries(phonons.size()+1);
  aParticleChange.SetSecondaryWeightByProcess(true);	// Weights set below
  for (G4Track* ph: phonons) aParticleChange.AddSecondary(ph);

  AddPolaron(aTrack, G4CMPDriftHolePolaron::Definition(),
	     aTrack.GetMomentumDirection(), 0.);
}

// Secondary at the parent's position and time, carrying its weight

void G4CMPBareToPolaron::AddPolaron(const G4Track& parent,
				    G4ParticleDefinition* pd,
				    const G4ThreeVector& dir, G4double ekin,
				    G4double massc2) {
  G4DynamicParticle* dp = new G4DynamicParticle(pd, dir, ekin);
  if (massc2 > 0.) dp->SetMass(massc2);		// Lattice polaron mass
  G4Track* sec = new G4Track(dp, parent.GetGlobalTime(), parent.GetPosition());
  sec->SetWeight(parent.GetWeight());
  sec->SetTouchableHandle(parent.GetTouchableHandle());

  aParticleChange.AddSecondary(sec);
}
