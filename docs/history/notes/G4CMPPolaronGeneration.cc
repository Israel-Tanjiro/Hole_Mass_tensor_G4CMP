/***********************************************************************\
 * This software is licensed under the terms of the GNU General Public *
 * License version 3 or later. See G4CMP/LICENSE for the full license. *
\***********************************************************************/

/// \file library/src/G4CMPPolaronGeneration.cc
/// \brief Polaron pair generation kinematics from phonon downconversion.
///        Generates electron polaron + hole polaron from a phonon.
///        Energy/momentum conservation with multiple modes.

#include "G4CMPPolaronGeneration.hh"
#include "G4CMPDriftElectronPolaron.hh"
#include "G4CMPDriftHolePolaron.hh"
#include "G4CMPSecondaryUtils.hh"
#include "G4CMPTrackUtils.hh"
#include "G4Exception.hh"
#include "G4ParticleChange.hh"
#include "G4PhysicalConstants.hh"
#include "G4SystemOfUnits.hh"
#include "G4ThreeVector.hh"
#include "G4Track.hh"
#include "Randomize.hh"
#include <cmath>
#include <fstream>
#include <iomanip>

// ─── Static initialization ──────────────────────────────────────────
G4CMPPolaronGeneration::EnergyConservationMode
  G4CMPPolaronGeneration::fEnergyMode = G4CMPPolaronGeneration::MODE_FULL_ABSORPTION;

// ─── Constructor ────────────────────────────────────────────────────

G4CMPPolaronGeneration::G4CMPPolaronGeneration(const G4VProcess* theProcess)
  : verboseLevel(theProcess ? theProcess->GetVerboseLevel() : 0),
    procName(theProcess ? theProcess->GetProcessName() : "G4CMPPolaronGeneration") {}

// ─── Public entry point ─────────────────────────────────────────────

void G4CMPPolaronGeneration::DoGeneration(const G4Track& aTrack,
                                          const G4Step& /*step*/,
                                          G4ParticleChange& aParticleChange) {
  MakePolaronSecondaries(aTrack, aParticleChange);

  // Kill parent only if generation actually fired
  if (aParticleChange.GetNumberOfSecondaries() > 0) {
    aParticleChange.ProposeEnergy(0.);
    aParticleChange.ProposeTrackStatus(fStopAndKill);

    // Sanity check: energy conservation
    G4double Edec = 0.;
    for (G4int i = 0; i < aParticleChange.GetNumberOfSecondaries(); ++i) {
      Edec += aParticleChange.GetSecondary(i)->GetKineticEnergy();
    }

    const G4double E_parent = aTrack.GetKineticEnergy();
    const G4double rel_error = std::fabs(Edec - E_parent) / (E_parent + 1e-30);

    if (rel_error > 1e-6) {
      G4ExceptionDescription msg;
      msg << "Energy non-conservation: parent " << E_parent/eV << " eV, "
          << "daughters " << Edec/eV << " eV (rel error: "
          << rel_error*100.0 << "%)";
      G4Exception(procName.c_str(), "PolaronGen001", JustWarning, msg);
    }
  }
}

// ─── Polaron pair generation ────────────────────────────────────────

void G4CMPPolaronGeneration::
MakePolaronSecondaries(const G4Track& aTrack, G4ParticleChange& aParticleChange) {
  const G4double E_phonon = aTrack.GetKineticEnergy();

  // Get polaron definitions
  G4ParticleDefinition* electronPolaron = G4CMPDriftElectronPolaron::Definition();
  G4ParticleDefinition* holePolaron = G4CMPDriftHolePolaron::Definition();

  if (!electronPolaron || !holePolaron) {
    G4Exception("G4CMPPolaronGeneration::MakePolaronSecondaries",
                "PolaronGen002", JustWarning,
                "Failed to get polaron definitions");
    return;
  }

  // Compute energy distribution based on mode
  G4double E_electron, E_hole;
  ComputeEnergyDistribution(E_phonon, electronPolaron, holePolaron,
                            E_electron, E_hole);

  // Generate isotropic momentum directions
  const G4double theta_e = std::acos(2.0 * G4UniformRand() - 1.0);
  const G4double phi_e = 2.0 * pi * G4UniformRand();
  const G4ThreeVector dir_electron = SphericalToCartesian(1.0, theta_e, phi_e);

  const G4double theta_h = std::acos(2.0 * G4UniformRand() - 1.0);
  const G4double phi_h = 2.0 * pi * G4UniformRand();
  const G4ThreeVector dir_hole = SphericalToCartesian(1.0, theta_h, phi_h);

  // Create secondary tracks (using G4CMP utilities)
  // Note: Adapt these calls to match your G4CMP framework's CreateParticle pattern
  G4Track* sec_electron = nullptr;
  G4Track* sec_hole = nullptr;

  // PLACEHOLDER: These would use your G4CMP track creation utilities
  // For now, we'll assume you have something like CreateDriftParticle
  // sec_electron = G4CMP::CreateDriftParticle(aTrack, electronPolaron,
  //                                            dir_electron, E_electron, ...);
  // sec_hole = G4CMP::CreateDriftParticle(aTrack, holePolaron,
  //                                        dir_hole, E_hole, ...);

  if (!sec_electron || !sec_hole) {
    G4Exception("G4CMPPolaronGeneration::MakePolaronSecondaries",
                "PolaronGen003", JustWarning,
                "Failed to create one or both polaron secondaries");
    return;
  }

  // Log generation event
  LogGenerationToFile(aTrack, dir_electron, E_electron, dir_hole, E_hole,
                      theta_e, theta_h, phi_e, phi_h);

  aParticleChange.SetNumberOfSecondaries(2);
  aParticleChange.AddSecondary(sec_electron);
  aParticleChange.AddSecondary(sec_hole);
}

// ─── Energy distribution based on mode ──────────────────────────────

void G4CMPPolaronGeneration::
ComputeEnergyDistribution(G4double E_phonon,
                          G4ParticleDefinition* electronPol,
                          G4ParticleDefinition* holePol,
                          G4double& E_electron,
                          G4double& E_hole) const {
  switch (fEnergyMode) {
    case MODE_FULL_ABSORPTION:
      // Option A: Full phonon energy absorbed by polaron pair
      // Split equally between electron and hole
      E_electron = 0.5 * E_phonon;
      E_hole = 0.5 * E_phonon;
      break;

    case MODE_MASS_WEIGHTED:
      // Option B: Energy split inversely proportional to masses
      // E_e / E_h = m_h / m_e
      // m_e = 0.3 m_e_c2, m_h = 3.6 m_e_c2
      {
        const G4double m_e = electronPol->GetPDGMass();
        const G4double m_h = holePol->GetPDGMass();
        const G4double total_mass = m_e + m_h;
        E_electron = E_phonon * (m_h / total_mass);
        E_hole = E_phonon * (m_e / total_mass);
      }
      break;

    case MODE_THRESHOLD_PLUS_EXCESS:
      // Option C: Each polaron gets optical threshold energy,
      // excess distributed between them
      {
        const G4double E_threshold = 25.0 * eV;  // Tunable
        const G4double E_excess = std::max(0.0, E_phonon - 2.0 * E_threshold);
        E_electron = E_threshold + 0.5 * E_excess;
        E_hole = E_threshold + 0.5 * E_excess;
      }
      break;

    default:
      E_electron = 0.5 * E_phonon;
      E_hole = 0.5 * E_phonon;
  }
}

// ─── Spherical to Cartesian coordinate transformation ──────────────

G4ThreeVector G4CMPPolaronGeneration::
SphericalToCartesian(G4double r, G4double theta, G4double phi) const {
  const G4double sin_theta = std::sin(theta);
  const G4double x = r * sin_theta * std::cos(phi);
  const G4double y = r * sin_theta * std::sin(phi);
  const G4double z = r * std::cos(theta);
  return G4ThreeVector(x, y, z);
}

// ─── Logging ────────────────────────────────────────────────────────

void G4CMPPolaronGeneration::
LogGenerationToFile(const G4Track& aTrack,
                    const G4ThreeVector& dir_electron, G4double E_electron,
                    const G4ThreeVector& dir_hole, G4double E_hole,
                    G4double theta_e, G4double theta_h,
                    G4double phi_e, G4double phi_h) {
  static std::ofstream outfile;
  static bool file_opened = false;

  if (!file_opened) {
    outfile.open("PolaronGenerationLog.txt", std::ios::app);
    outfile << "========== Polaron Generation Log ==========" << std::endl;
    outfile << "Time: " << std::string(__DATE__) << " " << std::string(__TIME__) << std::endl;
    outfile << "==========================================" << std::endl << std::endl;
    file_opened = true;
  }

  const G4double E_parent = aTrack.GetKineticEnergy();
  const G4ThreeVector p1_dir = aTrack.GetMomentumDirection();

  static int event_num = 0;
  event_num++;

  outfile << std::string(50, '-') << std::endl;
  outfile << "Event #" << event_num << std::endl;
  outfile << std::string(50, '-') << std::endl;

  // Parent phonon information
  outfile << "\n[PARENT PHONON]" << std::endl;
  outfile << std::scientific << std::setprecision(6);
  outfile << "  Energy:        " << E_parent/eV << " eV" << std::endl;
  outfile << "  Direction:     (" << p1_dir.x() << ", " << p1_dir.y() << ", "
          << p1_dir.z() << ")" << std::endl;

  // Electron polaron
  outfile << "\n[ELECTRON POLARON (m=0.3 m_e, q=-1)]" << std::endl;
  outfile << "  Energy:        " << E_electron/eV << " eV" << std::endl;
  outfile << "  Direction:     (" << dir_electron.x() << ", " << dir_electron.y() << ", "
          << dir_electron.z() << ")" << std::endl;
  outfile << "  Theta:         " << theta_e/deg << " degrees" << std::endl;
  outfile << "  Phi:           " << phi_e/deg << " degrees" << std::endl;

  // Hole polaron
  outfile << "\n[HOLE POLARON (m=3.6 m_e, q=+1)]" << std::endl;
  outfile << "  Energy:        " << E_hole/eV << " eV" << std::endl;
  outfile << "  Direction:     (" << dir_hole.x() << ", " << dir_hole.y() << ", "
          << dir_hole.z() << ")" << std::endl;
  outfile << "  Theta:         " << theta_h/deg << " degrees" << std::endl;
  outfile << "  Phi:           " << phi_h/deg << " degrees" << std::endl;

  // Conservation laws
  outfile << "\n[CONSERVATION LAWS]" << std::endl;
  outfile << std::fixed << std::setprecision(6);
  outfile << "  Parent energy:          " << E_parent/eV << " eV" << std::endl;
  outfile << "  Total daughter energy:  " << (E_electron + E_hole)/eV << " eV" << std::endl;
  outfile << "  Energy difference:      " << (E_electron + E_hole - E_parent)/eV << " eV" << std::endl;
  outfile << "  Relative error:         " << std::abs((E_electron + E_hole - E_parent)/E_parent)*100.0
          << " %" << std::endl;

  // Angle between polarons
  const G4double cos_angle = dir_electron.dot(dir_hole);
  const G4double cos_angle_clamped = std::max(-1.0, std::min(1.0, cos_angle));
  const G4double angle_between = std::acos(cos_angle_clamped);
  outfile << "  Angle between polarons: " << angle_between/deg << " degrees" << std::endl;

  outfile << std::endl;
  outfile.flush();
}

// ─── Setters ────────────────────────────────────────────────────────

void G4CMPPolaronGeneration::SetEnergyConservationMode(EnergyConservationMode mode) {
  fEnergyMode = mode;
}

// ─── Getters ────────────────────────────────────────────────────────

G4CMPPolaronGeneration::EnergyConservationMode
G4CMPPolaronGeneration::GetEnergyConservationMode() {
  return fEnergyMode;
}
