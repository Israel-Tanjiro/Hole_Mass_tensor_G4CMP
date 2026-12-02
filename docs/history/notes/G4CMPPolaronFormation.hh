#ifndef G4CMPPolaronFormation_h
#define G4CMPPolaronFormation_h 1

#include "G4VDiscreteProcess.hh"
#include "G4Track.hh"
#include "G4Step.hh"
#include "G4ParticleChangeForLoss.hh"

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

class G4CMPPolaronFormation : public G4VDiscreteProcess {
public:
  explicit G4CMPPolaronFormation(const G4String& aName = "PolaronFormation");
  ~G4CMPPolaronFormation();

  // Process interface
  G4bool IsApplicable(const G4ParticleDefinition& aPD) override;

  G4double PostStepGetPhysicalInteractionLength(
      const G4Track& aTrack,
      G4double previousStepSize,
      G4ForceCondition* condition) override;

  G4VParticleChange* PostStepDoIt(const G4Track& aTrack,
                                  const G4Step& aStep) override;

  // Debug parameters (easily changed via setter methods)
  void SetAlphaElectron(G4double alpha) { ALPHA_ELECTRON = alpha; }
  void SetAlphaHole(G4double alpha) { ALPHA_HOLE = alpha; }
  void SetFormationEnergy(G4double eV) { FORMATION_ENERGY = eV; }
  void SetVerboseLevel(G4int v) { fVerboseLevel = v; }

  G4double GetAlphaElectron() const { return ALPHA_ELECTRON; }
  G4double GetAlphaHole() const { return ALPHA_HOLE; }
  G4double GetFormationEnergy() const { return FORMATION_ENERGY; }
  G4int GetVerboseLevel() const { return fVerboseLevel; }
  G4int GetPolaronsFormed() const { return fPolaronsFormed; }

protected:
  // Helper methods
  G4double GetMassEnhancementFactor(G4double alpha) const;
  void UpdateCarrierMass(G4Track& aTrack, G4bool isElectron);
  void EmitPolaronPhonons(G4Track& aTrack, G4double formation_energy);

private:
  // Debug parameters
  static constexpr G4double ALPHA_ELECTRON = 1.2;      // Fröhlich coupling
  static constexpr G4double ALPHA_HOLE = 1.2;
  static constexpr G4double FORMATION_ENERGY = 1.0;    // eV (Stokes shift)
  static constexpr G4double HW_LO = 0.060;             // eV (LO phonon energy)

  G4ParticleChangeForLoss aParticleChange;

  G4int fVerboseLevel;
  G4int fPolaronsFormed;
};

#endif
