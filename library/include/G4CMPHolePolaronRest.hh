/***********************************************************************\
 * This software is licensed under the terms of the GNU General Public *
 * License version 3 or later. See G4CMP/LICENSE for the full license. *
\***********************************************************************/

/// \file library/include/G4CMPHolePolaronRest.hh
/// \brief At-rest process for self-trapped hole polarons.
///
/// Geant4 deletes zero-energy secondaries that have no at-rest process
/// (G4SteppingManager::ProcessSecondariesFromParticleChange), so without
/// this process a hole polaron created at rest by G4CMPBareToPolaron would
/// never be tracked and its trap position would be lost.  This process acts
/// immediately (no random numbers) and ends the track with one zero-length
/// step at the trap position, visible to stepping/tracking actions.
//
// 20261202  I. Hernandez -- New process (piece 4 of the polaron chain).

#ifndef G4CMPHolePolaronRest_hh
#define G4CMPHolePolaronRest_hh 1

#include "G4VRestProcess.hh"


class G4CMPHolePolaronRest : public G4VRestProcess {
public:
  G4CMPHolePolaronRest(const G4String& name="G4CMPHolePolaronRest");
  virtual ~G4CMPHolePolaronRest() {;}

  virtual G4bool IsApplicable(const G4ParticleDefinition& aPD);

  // Immediate, no random numbers
  virtual G4double AtRestGetPhysicalInteractionLength(const G4Track&,
						      G4ForceCondition* cond);

  virtual G4VParticleChange* AtRestDoIt(const G4Track& aTrack,
					const G4Step& aStep);

protected:
  virtual G4double GetMeanLifeTime(const G4Track&, G4ForceCondition* cond);

private:
  G4CMPHolePolaronRest(G4CMPHolePolaronRest&);
  G4CMPHolePolaronRest& operator=(const G4CMPHolePolaronRest& right);
};

#endif	/* G4CMPHolePolaronRest_hh */
