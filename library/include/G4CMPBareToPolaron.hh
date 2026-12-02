/***********************************************************************\
 * This software is licensed under the terms of the GNU General Public *
 * License version 3 or later. See G4CMP/LICENSE for the full license. *
\***********************************************************************/

/// \file library/include/G4CMPBareToPolaron.hh
/// \brief Convert bare charge carriers to polarons in polar crystals.
///
/// Active only in lattices with polar LO modes (config 'loMode'); in any
/// other lattice the process never limits a step and draws no random
/// numbers, so non-polar simulations are unchanged.
///
/// Electron: converts when its kinetic energy drops below the lowest LO
///   energy (end of the LO cascade), within 1e-6 relative: energies exactly
///   at threshold arise from mode-energy coincidences (111.3 - 63.3 = 48.0
///   meV), where the emission rate vanishes.  The momentum p is kept; the polaron
///   (G4CMPDriftElectronPolaron, mass m_p from lattice 'polaronMass_e', else
///   the particle mass) gets E' = p^2/2m_p (relativistic
///   form), and E_bare - E' (> 0, since m_p > m*) is deposited locally as
///   non-ionizing energy.  No binding-energy subtraction (weak-coupling
///   self-energy is a band shift).  Valid for an isotropic Gamma valley.
///
/// Hole: self-traps at creation.  A G4CMPDriftHolePolaron is created at
///   rest at the same point (never drifts); kinetic + self-trapping energy
///   (lattice 'holeSelfTrap') become phonons at that point (Debye-energy
///   split, downsampled), or a local deposit if /g4cmp/holeEnergyToPhonons
///   is false.
//
// 20261202  I. Hernandez -- New process (piece 4 of the polaron chain).
// 20261202  I. Hernandez -- Polaron mass from lattice 'polaronMass_e'.

#ifndef G4CMPBareToPolaron_hh
#define G4CMPBareToPolaron_hh 1

#include "G4CMPVDriftProcess.hh"

class G4CMPEnergyPartition;


class G4CMPBareToPolaron : public G4CMPVDriftProcess {
public:
  G4CMPBareToPolaron(const G4String& name="G4CMPBareToPolaron");
  virtual ~G4CMPBareToPolaron();

  // Bare electrons and holes only (not polarons)
  virtual G4bool IsApplicable(const G4ParticleDefinition& aPD);

  // Zero step when conversion is due, else DBL_MAX; no random numbers
  virtual G4double
  PostStepGetPhysicalInteractionLength(const G4Track& track,
				       G4double previousStepSize,
				       G4ForceCondition* condition);

  virtual G4VParticleChange* PostStepDoIt(const G4Track& aTrack,
					  const G4Step& aStep);

  // True if current lattice supports polarons (has LO modes)
  G4bool IsPolarLattice() const;

  // Electron conversion threshold: lowest LO energy (DBL_MAX if none)
  G4double ElectronThreshold() const;

  // Polaron kinetic energy for momentum magnitude p (relativistic)
  static G4double PolaronEnergy(G4double pmag, G4double massc2);

  // Electron polaron m c^2: lattice 'polaronMass_e', else particle mass
  G4double PolaronMassC2() const;

protected:
  virtual G4double GetMeanFreePath(const G4Track&, G4double,
				   G4ForceCondition* condition);

  G4bool ConversionDue(const G4Track& track);
  void ConvertElectron(const G4Track& aTrack);
  void ConvertHole(const G4Track& aTrack);

  // Add secondary at parent position/time with parent weight
  void AddPolaron(const G4Track& parent, G4ParticleDefinition* pd,
		  const G4ThreeVector& dir, G4double ekin, G4double massc2=0.);

private:
  G4CMPEnergyPartition* partitioner;

  // hide assignment operators as private
  G4CMPBareToPolaron(G4CMPBareToPolaron&);
  G4CMPBareToPolaron& operator=(const G4CMPBareToPolaron& right);
};

#endif	/* G4CMPBareToPolaron_hh */
