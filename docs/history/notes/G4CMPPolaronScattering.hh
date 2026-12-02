/***********************************************************************\
 * This software is licensed under the terms of the GNU General Public *
 * License version 3 or later. See G4CMP/LICENSE for the full license. *
\***********************************************************************/

/// \file library/include/G4CMPPolaronScattering.hh
/// \brief Process class for polaron scattering (acoustic, optical, impurity)
///
/// This process implements three scattering mechanisms for polarons:
/// - Acoustic phonon scattering (Bardeen-Shockley)
/// - Optical phonon scattering (Fröhlich, 6 LO modes)
/// - Impurity scattering (Conwell-Weisskopf, elastic)
///
/// Uses Mathiessen's rule: Γ_total = Γ_acoustic + Γ_optical + Γ_impurity
/// References: Heinz et al. PRL 90, 247401 (2003); Jacoboni & Reggiani 1983

#ifndef G4CMPPolaronScattering_hh
#define G4CMPPolaronScattering_hh

#include "G4CMPVProcess.hh"

class G4CMPPolaronScatteringRate;
class G4CMPPolaronScatteringKinematics;

class G4CMPPolaronScattering : public G4CMPVProcess {
public:
  /// Constructor
  G4CMPPolaronScattering(const G4String& processName = "PolaronScattering");

  /// Destructor
  virtual ~G4CMPPolaronScattering();

  // ──────────────────────────────────────────────────────────────────
  // REQUIRED VIRTUAL METHODS
  // ──────────────────────────────────────────────────────────────────

  /// Check if process applies to this particle type
  /// Returns true for electron and hole polarons
  virtual G4bool IsApplicable(const G4ParticleDefinition& aPD);

  /// Get the interaction length (PostStep)
  /// Γ = Rate / v_polaron
  virtual G4double PostStepGetPhysicalInteractionLength(
    const G4Track& track,
    G4double previousStepSize,
    G4ForceCondition* condition);

  /// Execute the scattering process
  /// - Selects mechanism (acoustic, optical, or impurity)
  /// - Generates secondary particles or applies elastic deflection
  /// - Updates track energy and direction
  virtual G4VParticleChange* PostStepDoIt(
    const G4Track& aTrack,
    const G4Step& aStep);

  // ──────────────────────────────────────────────────────────────────
  // DIAGNOSTICS
  // ──────────────────────────────────────────────────────────────────

  /// Set verbose level for debugging
  virtual void SetVerboseLevel(G4int vb);

  /// Print process info
  virtual void PrintInfo();

private:
  // ──────────────────────────────────────────────────────────────────
  // MEMBER VARIABLES
  // ──────────────────────────────────────────────────────────────────

  G4CMPPolaronScatteringRate* fScatteringRate;       ///< Rate calculator
  G4CMPPolaronScatteringKinematics* fKinematics;    ///< Kinematics handler

  G4int fVerboseLevel;

  // ──────────────────────────────────────────────────────────────────
  // HELPER METHODS
  // ──────────────────────────────────────────────────────────────────

  /// Execute scattering event based on mechanism choice
  void DoScatteringEvent(const G4Track& aTrack, G4ParticleChange& aChange,
                         G4int mechanism);

  /// Acoustic scattering handler (inelastic)
  void ApplyAcousticScattering(const G4Track& aTrack, G4ParticleChange& aChange);

  /// Optical scattering handler (inelastic)
  void ApplyOpticalScattering(const G4Track& aTrack, G4ParticleChange& aChange);

  /// Impurity scattering handler (elastic)
  void ApplyImpurityScattering(const G4Track& aTrack, G4ParticleChange& aChange);
};

#endif  // G4CMPPolaronScattering_hh
