/***********************************************************************\
 * This software is licensed under the terms of the GNU General Public *
 * License version 3 or later. See G4CMP/LICENSE for the full license. *
\***********************************************************************/

/// \file library/include/G4CMPLOPhononEmission.hh
/// \brief Polar LO phonon emission (Froehlich) by bare electrons.
///
/// Active only in lattices with LO modes ('loMode'); elsewhere the step
/// length is DBL_MAX and no random numbers are drawn.
///
/// Rate: G4CMPLOPhononRate with unit angular weights (upper bound).  At each
/// interaction: choose mode s by its share of the rate; sample the momentum
/// transfer q log-uniformly in [p - p', p + p'] (dGamma/dq ~ 1/q for the
/// Froehlich matrix element), azimuth uniform about p; accept with
/// cos^2(theta_q) (E || c modes) or sin^2(theta_q) (E perp c), theta_q the
/// angle of q to the lattice z axis (c).  Rejection: no change (thinning).
/// Accepted: p' = p - q, E' = E - hbar w_s exactly; hbar w_s becomes acoustic
/// phonons at the emission point (G4CMPEnergyPartition), or a local deposit
/// if /g4cmp/loEnergyToPhonons is false.
///
/// Assumes an isotropic single (Gamma) electron valley, as in sapphire.
//
// 20261202  I. Hernandez -- New process (piece 5a of the polaron chain).

#ifndef G4CMPLOPhononEmission_hh
#define G4CMPLOPhononEmission_hh 1

#include "G4CMPVDriftProcess.hh"

class G4CMPEnergyPartition;
class G4CMPLOPhononRate;


class G4CMPLOPhononEmission : public G4CMPVDriftProcess {
public:
  G4CMPLOPhononEmission(const G4String& name="G4CMPLOPhononEmission");
  virtual ~G4CMPLOPhononEmission();

  // Bare electrons only
  virtual G4bool IsApplicable(const G4ParticleDefinition& aPD);

  // DBL_MAX without random numbers outside polar lattices; inside, the
  // standard discrete-process length (no minimum-step override)
  virtual G4double
  PostStepGetPhysicalInteractionLength(const G4Track& track,
				       G4double previousStepSize,
				       G4ForceCondition* condition);

  virtual G4VParticleChange* PostStepDoIt(const G4Track& aTrack,
					  const G4Step& aStep);

  // Counters for validation (thread-local process instance)
  G4long GetNumberOfAttempts() const { return nAttempts; }
  G4long GetNumberOfEmissions() const { return nEmissions; }
  void ResetCounters() { nAttempts = nEmissions = 0; }

protected:
  G4int ChooseMode(G4double Ekin) const;
  void DepositPhononEnergy(const G4Track& aTrack, G4double hw);

private:
  G4CMPLOPhononRate* loRate;		// Owned by base (rateModel)
  G4CMPEnergyPartition* partitioner;
  G4long nAttempts, nEmissions;

  G4CMPLOPhononEmission(G4CMPLOPhononEmission&);
  G4CMPLOPhononEmission& operator=(const G4CMPLOPhononEmission& right);
};

#endif	/* G4CMPLOPhononEmission_hh */
