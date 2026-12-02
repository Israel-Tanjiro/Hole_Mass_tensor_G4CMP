/***********************************************************************\
 * This software is licensed under the terms of the GNU General Public *
 * License version 3 or later. See G4CMP/LICENSE for the full license. *
\***********************************************************************/

/// \file library/src/G4CMPHolePolaronRest.cc
/// \brief At-rest process for self-trapped hole polarons (see header).
//
// 20261202  I. Hernandez -- New process (piece 4 of the polaron chain).
// 20261202  I. Hernandez -- Register the self-trapped hole in G4CMPTrappedChargeRegistry.

#include "G4CMPHolePolaronRest.hh"
#include "G4CMPTrappedChargeRegistry.hh"
#include "G4CMPProcessSubType.hh"
#include "G4CMPUtils.hh"
#include "G4Track.hh"


G4CMPHolePolaronRest::G4CMPHolePolaronRest(const G4String& name)
  : G4VRestProcess(name, fPhonon) {
  SetProcessSubType(fHolePolaronRest);
}

G4bool G4CMPHolePolaronRest::IsApplicable(const G4ParticleDefinition& aPD) {
  return G4CMP::IsHolePolaron(aPD);
}

G4double G4CMPHolePolaronRest::
AtRestGetPhysicalInteractionLength(const G4Track&, G4ForceCondition* cond) {
  *cond = NotForced;
  return 0.;
}

G4double G4CMPHolePolaronRest::GetMeanLifeTime(const G4Track&,
					       G4ForceCondition* cond) {
  *cond = NotForced;
  return 0.;
}

// Trap position is the current position; nothing else to do

G4VParticleChange* G4CMPHolePolaronRest::AtRestDoIt(const G4Track& aTrack,
						    const G4Step&) {
  aParticleChange.Initialize(aTrack);
  G4CMPTrappedChargeRegistry::Instance()->Add(aTrack);	// Trap position, +e
  aParticleChange.ProposeTrackStatus(fStopAndKill);
  return &aParticleChange;
}
