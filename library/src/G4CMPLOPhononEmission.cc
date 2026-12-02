/***********************************************************************\
 * This software is licensed under the terms of the GNU General Public *
 * License version 3 or later. See G4CMP/LICENSE for the full license. *
\***********************************************************************/

/// \file library/src/G4CMPLOPhononEmission.cc
/// \brief Polar LO phonon emission (Froehlich) by bare electrons.
///	See header for the sampling scheme.
//
// 20261202  I. Hernandez -- New process (piece 5a of the polaron chain).

#include "G4CMPLOPhononEmission.hh"
#include "G4CMPConfigManager.hh"
#include "G4CMPEnergyPartition.hh"
#include "G4CMPLOPhononRate.hh"
#include "G4CMPProcessSubType.hh"
#include "G4CMPUtils.hh"
#include "G4LatticeManager.hh"
#include "G4LatticePhysical.hh"
#include "G4PhysicalConstants.hh"
#include "G4Step.hh"
#include "G4StepPoint.hh"
#include "G4SystemOfUnits.hh"
#include "G4Track.hh"
#include "Randomize.hh"
#include <cfloat>
#include <cmath>


G4CMPLOPhononEmission::G4CMPLOPhononEmission(const G4String& name)
  : G4CMPVDriftProcess(name, fLOPhononEmission), loRate(new G4CMPLOPhononRate),
    partitioner(new G4CMPEnergyPartition), nAttempts(0), nEmissions(0) {
  UseRateModel(loRate);				// Base class owns it
  partitioner->UseDownsampling(false);		// Apply preset scaling factors
}

G4CMPLOPhononEmission::~G4CMPLOPhononEmission() {
  delete partitioner;
}

G4bool G4CMPLOPhononEmission::IsApplicable(const G4ParticleDefinition& aPD) {
  return G4CMP::IsElectron(aPD);
}


// Inactive (and RNG-free) outside polar lattices

G4double G4CMPLOPhononEmission::
PostStepGetPhysicalInteractionLength(const G4Track& track,
				     G4double previousStepSize,
				     G4ForceCondition* condition) {
  const G4LatticePhysical* lat =
    G4LatticeManager::GetLatticeManager()->GetLattice(track.GetVolume());
  if (!lat || lat->NumberOfLOModes() == 0) {
    *condition = NotForced;
    return DBL_MAX;
  }

  return G4VDiscreteProcess::PostStepGetPhysicalInteractionLength(track,
						  previousStepSize, condition);
}


// Pick mode by its share of the (unit-weight) rate

G4int G4CMPLOPhononEmission::ChooseMode(G4double Ekin) const {
  const G4double total = loRate->TotalRate(Ekin);
  if (total <= 0.) return -1;

  G4double r = G4UniformRand()*total;
  const G4int nmode = theLattice->NumberOfLOModes();
  G4int last = -1;
  for (G4int i=0; i<nmode; i++) {
    const G4double ri = loRate->ModeRate(i, Ekin);
    if (ri <= 0.) continue;
    last = i;
    if (r < ri) return i;
    r -= ri;
  }
  return last;				// Rounding at the upper edge
}


G4VParticleChange*
G4CMPLOPhononEmission::PostStepDoIt(const G4Track& aTrack,
				    const G4Step& aStep) {
  aParticleChange.Initialize(aTrack);

  // No interaction at a volume boundary (as G4CMPLukeScattering)
  if (aStep.GetPostStepPoint()->GetStepStatus() == fGeomBoundary)
    return G4VDiscreteProcess::PostStepDoIt(aTrack, aStep);

  ClearNumberOfInteractionLengthLeft();		// Fresh MFP next step
  nAttempts++;

  loRate->SetLattice(theLattice);
  const G4int iv = GetValleyIndex(aTrack);
  const G4ThreeVector p =
    GetLocalDirection(aStep.GetPostStepPoint()->GetMomentum());
  const G4double E = theLattice->MapPtoEkin(iv, p);

  const G4int mode = ChooseMode(E);
  if (mode < 0) return &aParticleChange;	// Below all thresholds

  const G4double hw = theLattice->GetLOEnergy(mode);
  const G4double Ef = E - hw;			// > 0: ModeRate needs E > hw
  const G4double pin = p.mag();
  const G4double pout = theLattice->MapEkintoP(iv, p.unit(), Ef).mag();

  // Momentum transfer |q| log-uniform in [pin-pout, pin+pout]; angle of p'
  // from q^2 = pin^2 + pout^2 - 2 pin pout cos(theta'); azimuth uniform
  const G4double qmin = pin - pout, qmax = pin + pout;
  const G4double qmag = qmin*std::pow(qmax/qmin, G4UniformRand());
  G4double cosT = (pin*pin + pout*pout - qmag*qmag)/(2.*pin*pout);
  cosT = std::max(-1., std::min(1., cosT));
  const G4double phi = twopi*G4UniformRand();

  const G4ThreeVector pdir = p.unit();
  G4ThreeVector pfvec = pdir;
  pfvec.rotate(pdir.orthogonal(), std::acos(cosT));
  pfvec.rotate(pdir, phi);
  pfvec *= pout;

  // Thinning: accept with cos^2 / sin^2 of q to the c axis (lattice z)
  G4ThreeVector qLat = p - pfvec;
  theLattice->RotateToLattice(qLat);
  if (G4UniformRand() >= loRate->ModeWeight(mode, qLat))
    return &aParticleChange;			// Rejected: no emission

  nEmissions++;
  if (verboseLevel>1) {
    G4cout << GetProcessName() << ": E " << E/eV << " eV, emits mode "
	   << mode << " (" << hw/(1.e-3*eV) << " meV), E' " << Ef/eV << " eV"
	   << G4endl;
  }

  RotateToGlobalDirection(pfvec);
  FillParticleChange(iv, Ef, pfvec);
  DepositPhononEnergy(aTrack, hw);

  return &aParticleChange;
}


// LO phonon energy -> acoustic phonons at this point, or local deposit

void G4CMPLOPhononEmission::DepositPhononEnergy(const G4Track& aTrack,
						G4double hw) {
  if (!G4CMPConfigManager::LOEnergyToPhonons()) {
    aParticleChange.ProposeNonIonizingEnergyDeposit(hw);
    return;
  }

  *(G4CMPProcessUtils*)partitioner = *(G4CMPProcessUtils*)this;
  partitioner->SetVerboseLevel(verboseLevel);
  partitioner->UseVolume(aTrack.GetVolume());

  partitioner->ComputePhononSampling(hw);
  partitioner->DoPartition(0., hw);
  partitioner->GetSecondaries(&aParticleChange);

  if (aParticleChange.GetNumberOfSecondaries() == 0)
    aParticleChange.ProposeNonIonizingEnergyDeposit(hw);
}
