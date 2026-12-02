// ============================================================================
// USAGE_EXAMPLE.cc
// Example of how to integrate and use the polaron generation module
// Copy this as reference; adapt to your simulation structure
// ============================================================================

#include "G4PhononPolaronGeneration.hh"
#include "G4CMPPolaronGenerationRate.hh"
#include "G4CMPPolaronGeneration.hh"
#include "G4CMPDriftElectronPolaron.hh"
#include "G4CMPDriftHolePolaron.hh"
#include "G4ProcessManager.hh"
#include "G4ParticleTable.hh"
#include "G4SystemOfUnits.hh"

// ============================================================================
// Example 1: Minimal Setup (default parameters)
// ============================================================================
void SetupPolaronGenerationMinimal() {
  // Create process
  G4PhononPolaronGeneration* polaronProcess =
    new G4PhononPolaronGeneration("phononPolaronGeneration");

  // Get a phonon particle (or any particle you want to enable polaron generation on)
  // This depends on your G4CMP framework - adjust as needed
  // G4ParticleDefinition* phonon = G4PhononLiquidHelium::Definition();

  // Register with particle manager
  // G4ProcessManager* pManager = phonon->GetProcessManager();
  // pManager->AddDiscreteProcess(polaronProcess);

  // That's it! Uses all default parameters.
  // Default: E_threshold = 25 THz, A = 1e10 Hz, α = 1.5
  // Default: MODE_FULL_ABSORPTION (equal energy split)
}

// ============================================================================
// Example 2: With Tuning (customize for your material)
// ============================================================================
void SetupPolaronGenerationTuned() {
  // Create process
  G4PhononPolaronGeneration* polaronProcess =
    new G4PhononPolaronGeneration("phononPolaronGeneration");

  // ─── Access and tune the rate model ─────────────────────────────────────

  // The rate model is created inside the process constructor
  // You access it like this:
  G4VPhononRateModel* rateModelBase = polaronProcess->GetModel();

  // Cast to our specific rate model
  G4CMPPolaronGenerationRate* polaronRate =
    dynamic_cast<G4CMPPolaronGenerationRate*>(rateModelBase);

  if (polaronRate) {
    // ──── Material-specific optical frequency ────────────────────────────
    // Sapphire (Al2O3): ~25 THz (default)
    // Diamond: ~40 THz
    // GaAs: ~8 THz
    // Adjust for your material:

    G4double optical_frequency_THz = 25.0;  // Sapphire
    polaronRate->SetOpticalFrequency(optical_frequency_THz * 1.0e12 * hertz);

    // ──── Rate prefactor A ────────────────────────────────────────────────
    // Controls overall generation rate: Γ = A × (E - E_th)^α
    // Larger A → faster generation
    // Default: 1.0e10 Hz
    // Tune based on comparison with expected rates

    G4double rate_prefactor = 1.0e10;  // Hz
    polaronRate->SetRatePrefactor(rate_prefactor * hertz);

    // ──── Power-law exponent α ───────────────────────────────────────────
    // Controls energy dependence:
    // α = 1.0 → linear (Γ ∝ E - E_th)
    // α = 1.5 → √(E - E_th) dependence (default)
    // α = 2.0 → quadratic (Γ ∝ (E - E_th)²)
    // Adjust based on physics or to match experimental data

    G4double rate_exponent = 1.5;
    polaronRate->SetRateExponent(rate_exponent);

    // ──── Optional: Set energy threshold directly ────────────────────────
    // Usually not needed; calculated from optical frequency
    // But if you want to override:
    // G4double E_threshold_eV = 25.0 * k_Boltzmann / eV;
    // polaronRate->SetEnergyThreshold(E_threshold_eV * eV);
  }

  // ─── Choose energy conservation mode ──────────────────────────────────
  // Three options; pick one based on your physics

  // Option A: Equal energy split (default, simplest)
  G4CMPPolaronGeneration::SetEnergyConservationMode(
      G4CMPPolaronGeneration::MODE_FULL_ABSORPTION);
  // E_e = E_h = E_phonon / 2

  // Option B: Mass-weighted split (more physical)
  // Uncomment if you prefer:
  // G4CMPPolaronGeneration::SetEnergyConservationMode(
  //     G4CMPPolaronGeneration::MODE_MASS_WEIGHTED);
  // E split inversely by m_h / m_e ≈ 12:1

  // Option C: Threshold-based split
  // Uncomment if you prefer:
  // G4CMPPolaronGeneration::SetEnergyConservationMode(
  //     G4CMPPolaronGeneration::MODE_THRESHOLD_PLUS_EXCESS);
  // Each gets E_threshold + (E - 2×E_threshold)/2

  // ─── Enable diagnostics (optional) ────────────────────────────────────
  polaronProcess->SetVerboseLevel(1);  // Prints to G4cout when events fire
                                       // 0 = quiet, 1 = minimal, 2+ = verbose

  // ─── Register with your particle ──────────────────────────────────────
  // Uncomment and adapt to your particle:
  // G4ParticleDefinition* phonon = G4PhononLiquidHelium::Definition();
  // if (phonon) {
  //   G4ProcessManager* pManager = phonon->GetProcessManager();
  //   pManager->AddDiscreteProcess(polaronProcess);
  // }
}

// ============================================================================
// Example 3: Comparing Energy Modes
// ============================================================================
void CompareEnergyModes(G4double E_phonon_eV) {
  // If you want to understand how energy splits in each mode,
  // here's the calculation:

  using namespace G4CMPPolaronGeneration;

  // Polaron masses (from your definitions)
  G4double m_e_polaron = 0.3;  // 0.3 m_e
  G4double m_h_polaron = 3.6;  // 3.6 m_e

  // Optical threshold (Sapphire)
  G4double E_threshold_eV = 25.0;  // Approximate value

  G4cout << "============ Energy Distribution Modes ============\n";
  G4cout << "Phonon energy: " << E_phonon_eV << " eV\n";
  G4cout << "Electron polaron mass: " << m_e_polaron << " m_e\n";
  G4cout << "Hole polaron mass: " << m_h_polaron << " m_e\n\n";

  // Mode A: Full Absorption
  {
    G4double E_e = 0.5 * E_phonon_eV;
    G4double E_h = 0.5 * E_phonon_eV;
    G4cout << "MODE_FULL_ABSORPTION (equal split):\n";
    G4cout << "  E_electron = " << E_e << " eV\n";
    G4cout << "  E_hole     = " << E_h << " eV\n";
    G4cout << "  Ratio E_e/E_h = " << E_e/E_h << "\n\n";
  }

  // Mode B: Mass-Weighted
  {
    G4double total_mass = m_e_polaron + m_h_polaron;
    G4double E_e = E_phonon_eV * (m_h_polaron / total_mass);
    G4double E_h = E_phonon_eV * (m_e_polaron / total_mass);
    G4cout << "MODE_MASS_WEIGHTED (inverse mass ratio):\n";
    G4cout << "  E_electron = " << E_e << " eV\n";
    G4cout << "  E_hole     = " << E_h << " eV\n";
    G4cout << "  Ratio E_e/E_h = " << E_e/E_h << "\n\n";
  }

  // Mode C: Threshold-Plus-Excess
  {
    G4double E_excess = std::max(0.0, E_phonon_eV - 2.0 * E_threshold_eV);
    G4double E_e = E_threshold_eV + 0.5 * E_excess;
    G4double E_h = E_threshold_eV + 0.5 * E_excess;
    G4cout << "MODE_THRESHOLD_PLUS_EXCESS (threshold-based):\n";
    G4cout << "  E_threshold = " << E_threshold_eV << " eV\n";
    G4cout << "  E_excess    = " << E_excess << " eV\n";
    G4cout << "  E_electron  = " << E_e << " eV\n";
    G4cout << "  E_hole      = " << E_h << " eV\n";
    G4cout << "  Ratio E_e/E_h = " << (E_h > 0 ? E_e/E_h : 0) << "\n\n";
  }
}

// ============================================================================
// Example 4: Reading and Parsing Log File (post-simulation)
// ============================================================================
#include <fstream>
#include <string>
#include <sstream>

void AnalyzePolaronGenerationLog(const std::string& log_filename) {
  std::ifstream logfile(log_filename);
  if (!logfile) {
    G4cerr << "Could not open log file: " << log_filename << G4endl;
    return;
  }

  G4int event_count = 0;
  G4double total_parent_energy = 0.;
  G4double total_daughter_energy = 0.;
  G4double max_energy_error = 0.;

  std::string line;
  while (std::getline(logfile, line)) {
    // Look for event headers
    if (line.find("Event #") != std::string::npos) {
      event_count++;
    }

    // Look for parent energy
    if (line.find("[PARENT PHONON]") != std::string::npos) {
      // Next line should be "Energy: XX.XX eV"
      std::getline(logfile, line);
      // Parse energy (depends on format; this is simplified)
      // In production, use proper parsing
    }

    // Look for energy conservation check
    if (line.find("Relative error:") != std::string::npos) {
      // Parse the percentage
      // This is simplified; use sscanf or regex in production
    }
  }

  G4cout << "\n=== Polaron Generation Summary ===\n";
  G4cout << "Total events: " << event_count << "\n";
  G4cout << "Detailed analysis requires proper log parsing.\n";
}

// ============================================================================
// Example 5: Complete Physics List Integration
// ============================================================================
// This shows how to integrate into your G4CMP physics setup

/*
// In your physics list constructor:
void MyPhysicsList::ConstructProcesses() {
  // ... other processes ...

  // Add polaron generation
  G4PhononPolaronGeneration* polaronGen =
    new G4PhononPolaronGeneration("phononPolaronGeneration");

  // Tune for your material (example: Sapphire)
  auto* rateModel = dynamic_cast<G4CMPPolaronGenerationRate*>(
      polaronGen->GetModel());
  if (rateModel) {
    rateModel->SetOpticalFrequency(25.0e12 * hertz);  // Sapphire
    rateModel->SetRatePrefactor(5.0e9 * hertz);       // Adjust as needed
    rateModel->SetRateExponent(1.5);
  }

  // Choose energy conservation mode
  G4CMPPolaronGeneration::SetEnergyConservationMode(
      G4CMPPolaronGeneration::MODE_MASS_WEIGHTED);

  // Enable diagnostics
  polaronGen->SetVerboseLevel(1);

  // Register for all phonon particles (or specific ones)
  G4ParticleTable* ptable = G4ParticleTable::GetParticleTable();
  for (size_t i = 0; i < ptable->entries(); ++i) {
    G4ParticleDefinition* particle = ptable->GetParticle(i);
    if (particle && /* check if it's a phonon */) {
      particle->GetProcessManager()->AddDiscreteProcess(polaronGen);
    }
  }
}
*/

// ============================================================================
// Example 6: Direct Rate Calculation (for debugging)
// ============================================================================
#include "G4Track.hh"

void TestRateCalculation() {
  // Create rate model
  G4CMPPolaronGenerationRate rateModel;

  // Test for various energies
  G4cout << "\n=== Rate vs. Energy ===\n";
  G4cout << "Energy (eV)  |  Rate (1/s)\n";
  G4cout << "─────────────┼──────────────────\n";

  G4double E_threshold = rateModel.GetEnergyThreshold() / eV;
  G4cout << "Threshold: " << E_threshold << " eV\n\n";

  for (G4double E_eV = E_threshold * 0.5; E_eV <= E_threshold * 3.0; E_eV *= 1.5) {
    // Create a dummy track (you'd need to set this up properly)
    // For now, just show the calculation:

    G4double E_excess = E_eV - E_threshold;
    G4double A = rateModel.GetRatePrefactor() / hertz;
    G4double alpha = rateModel.GetRateExponent();

    G4double rate = (E_excess > 0) ? A * std::pow(E_excess, alpha) : 0;

    G4cout << std::fixed << std::setprecision(4)
           << E_eV << "         |  " << std::scientific << rate << "\n";
  }
}

// ============================================================================
// Main (just for testing, not for actual simulation)
// ============================================================================
/*
int main() {
  SetupPolaronGenerationMinimal();
  SetupPolaronGenerationTuned();

  // Test energy mode comparison
  CompareEnergyModes(100.0);  // 100 eV phonon

  // Test rate calculation
  TestRateCalculation();

  return 0;
}
*/

// ============================================================================
// End of Examples
// ============================================================================
