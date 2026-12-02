#ifndef G4CMPPolaronFormation_h
#define G4CMPPolaronFormation_h 1

#include "G4CMPVDriftProcess.hh"
#include "G4Track.hh"
#include "G4Step.hh"
#include "G4ParticleChangeForLoss.hh"
#include "G4VDiscreteProcess.hh"

// Forward declaration
class G4LatticeLogical;

/***********************************************************************\
 * Polaron Formation Process Header
 *
 * Physics: When electrons/holes are created in sapphire, they rapidly
 * self-trap into large polarons through lattice relaxation. This process:
 * 1. Enhances the carrier mass by factor (1 + α/6)
 * 2. Emits phonons totaling the formation energy ΔE_f
 * 3. Reduces carrier kinetic energy by the stokes shift
 *
 * Key Design: No new particle types. Carriers remain electrons/holes,
 * but their effective mass tensor is updated globally.
 ***********************************************************************/

class G4CMPPolaronFormation : public G4VDiscreteProcess{
public:
  explicit G4CMPPolaronFormation(const G4String& aName = "PolaronFormation");
  virtual ~G4CMPPolaronFormation();

  // Process interface
  virtual G4bool IsApplicable(const G4ParticleDefinition& aPD) override;

  virtual G4double GetMeanFreePath(const G4Track& aTrack,
                                    G4double previousStepSize,
                                    G4ForceCondition* condition) override;

  virtual G4VParticleChange* PostStepDoIt(const G4Track& aTrack,
                                          const G4Step& aStep) override;

  // Debug parameters (easily changed via setter methods)
  void SetAlphaElectron(G4double alpha) { ALPHA_ELECTRON = alpha; }
  void SetAlphaHole(G4double alpha) { ALPHA_HOLE = alpha; }
  void SetFormationEnergy(G4double eV) { FORMATION_ENERGY = eV; }
  void SetVerboseLevel(G4int v) { fVerboseLevel = v; }
  void SetLattice(G4LatticeLogical* lat) { fLattice = lat; }

  G4double GetAlphaElectron() const { return ALPHA_ELECTRON; }
  G4double GetAlphaHole() const { return ALPHA_HOLE; }
  G4double GetFormationEnergy() const { return FORMATION_ENERGY; }
  G4int GetVerboseLevel() const { return fVerboseLevel; }
  G4int GetPolaronsFormed() const { return fPolaronsFormed; }

protected:
  // Helper methods
  G4double GetMassEnhancementFactor(G4double alpha) const;
  void UpdateCarrierMass(const G4Track& aTrack, G4bool isElectron) const;
   void EmitPolaronPhonons(const G4Track& aTrack, G4double formation_energy) ;
private:
  // Member variables
  G4LatticeLogical* fLattice;
  
  // Static debug parameters (easily changeable)
  static G4double ALPHA_ELECTRON;
  static G4double ALPHA_HOLE;
  static G4double FORMATION_ENERGY;
  static G4double HW_LO;

  // Process tracking
  // G4ParticleChangeForLoss aParticleChange;
  G4ParticleChange aParticleChange;  // Use regular change, not "ForLoss"
  G4int fVerboseLevel;
  G4int fPolaronsFormed;
};

#endif