// testPolaronPlumbing: Check electron/hole polaron particle plumbing
//
// Usage: testPolaronPlumbing [-v N]
//
// Options: -v N	Set verbosity to N: 1 = print failures, 2 = print all
//
// Tests (return value = number of failures):
//  1. Particle definitions: names, charges, unique instances.
//  2. G4CMP::Is*Polaron() helpers; polarons are not IsChargeCarrier().
//  3. Process applicability: drift processes and track limiter accept
//     polarons; secondary production does not.
//  4. Surface property: polaron table defaults to the charge table
//     (minKElec -> minKEPolaron, minKHole -> minKHPolaron); a user table
//     set with FillPolaronMaterialPropertiesTable() is not overwritten.
//
// 20261201  I. Hernandez

#include "globals.hh"
#include "G4CMPDriftBoundaryProcess.hh"
#include "G4CMPDriftElectron.hh"
#include "G4CMPDriftElectronPolaron.hh"
#include "G4CMPDriftHole.hh"
#include "G4CMPDriftHolePolaron.hh"
#include "G4CMPSecondaryProduction.hh"
#include "G4CMPSurfaceProperty.hh"
#include "G4CMPTrackLimiter.hh"
#include "G4CMPUtils.hh"
#include "G4MaterialPropertiesTable.hh"
#include "G4PhononLong.hh"
#include "G4SystemOfUnits.hh"
#include <cstdlib>

namespace {
  G4int verbose = 0;
  G4int nfail = 0;

  void expect(const G4String& what, G4bool ok) {
    if (!ok) nfail++;
    if (verbose>1 || (verbose && !ok))
      G4cout << (ok ? "ok   " : "FAIL ") << what << G4endl;
  }

  G4double mptValue(G4MaterialPropertiesTable* t, const G4String& key) {
    return t->ConstPropertyExists(key) ? t->GetConstProperty(key) : -999.;
  }
}

void testParticles() {
  const G4ParticleDefinition* ep = G4CMPDriftElectronPolaron::Definition();
  const G4ParticleDefinition* hp = G4CMPDriftHolePolaron::Definition();

  expect("e-polaron name", ep->GetParticleName() == "G4CMPDriftElectronPolaron");
  expect("h-polaron name", hp->GetParticleName() == "G4CMPDriftHolePolaron");
  expect("e-polaron charge -e", ep->GetPDGCharge() == -eplus);
  expect("h-polaron charge +e", hp->GetPDGCharge() == +eplus);
  expect("singleton e-polaron", ep == G4CMPDriftElectronPolaron::Definition());
  expect("singleton h-polaron", hp == G4CMPDriftHolePolaron::Definition());
  expect("distinct from bare carriers",
	 ep != G4CMPDriftElectron::Definition() &&
	 hp != G4CMPDriftHole::Definition());
}

void testHelpers() {
  const G4ParticleDefinition* ep = G4CMPDriftElectronPolaron::Definition();
  const G4ParticleDefinition* hp = G4CMPDriftHolePolaron::Definition();
  const G4ParticleDefinition* e  = G4CMPDriftElectron::Definition();
  const G4ParticleDefinition* h  = G4CMPDriftHole::Definition();
  const G4ParticleDefinition* ph = G4PhononLong::Definition();

  expect("IsElectronPolaron(e-pol)", G4CMP::IsElectronPolaron(ep));
  expect("IsHolePolaron(h-pol)", G4CMP::IsHolePolaron(hp));
  expect("!IsElectronPolaron(h-pol)", !G4CMP::IsElectronPolaron(hp));
  expect("!IsHolePolaron(e-pol)", !G4CMP::IsHolePolaron(ep));
  expect("IsPolaron(both)", G4CMP::IsPolaron(ep) && G4CMP::IsPolaron(hp));
  expect("!IsPolaron(e,h,phonon)",
	 !G4CMP::IsPolaron(e) && !G4CMP::IsPolaron(h) && !G4CMP::IsPolaron(ph));
  expect("polarons not IsChargeCarrier",
	 !G4CMP::IsChargeCarrier(ep) && !G4CMP::IsChargeCarrier(hp));
  expect("reference overloads", G4CMP::IsPolaron(*ep) &&
	 G4CMP::IsElectronPolaron(*ep) && G4CMP::IsHolePolaron(*hp));
}

void testApplicability() {
  const G4ParticleDefinition& ep = *G4CMPDriftElectronPolaron::Definition();
  const G4ParticleDefinition& hp = *G4CMPDriftHolePolaron::Definition();
  const G4ParticleDefinition& e  = *G4CMPDriftElectron::Definition();

  G4CMPDriftBoundaryProcess driftB;
  G4CMPTrackLimiter limiter;
  G4CMPSecondaryProduction secProd;

  expect("drift boundary applies to e-polaron", driftB.IsApplicable(ep));
  expect("drift boundary applies to h-polaron", driftB.IsApplicable(hp));
  expect("drift boundary still applies to e-", driftB.IsApplicable(e));
  expect("track limiter applies to polarons",
	 limiter.IsApplicable(ep) && limiter.IsApplicable(hp));
  expect("secondary production skips polarons",
	 !secProd.IsApplicable(ep) && !secProd.IsApplicable(hp));
  expect("secondary production still skips e-", !secProd.IsApplicable(e));
}

void testSurfaceProperty() {
  // Full constructor with charge specular probability
  G4CMPSurfaceProperty surf("testSurf", 0.3, 0.8, 0.25, 1.5e3/mm, 2.5e3/mm,
			    0.1, 0.9, 0.0, 0.);

  G4MaterialPropertiesTable* q = surf.GetChargeMaterialPropertiesTablePointer();
  G4MaterialPropertiesTable* p = surf.GetPolaronMaterialPropertiesTablePointer();

  expect("default absProb copied", mptValue(p,"absProb") == mptValue(q,"absProb"));
  expect("default reflProb copied", mptValue(p,"reflProb") == mptValue(q,"reflProb"));
  expect("default specProb copied", mptValue(p,"specProb") == mptValue(q,"specProb"));
  expect("minKEPolaron = minKElec",
	 mptValue(p,"minKEPolaron") == mptValue(q,"minKElec"));
  expect("minKHPolaron = minKHole",
	 mptValue(p,"minKHPolaron") == mptValue(q,"minKHole"));
  expect("default values are the inputs",
	 mptValue(p,"absProb") == 0.3 && mptValue(p,"minKEPolaron") == 1.5e3/mm);

  // Charge table update propagates while no user polaron table exists
  surf.FillChargeMaterialPropertiesTable(0.5, 0.7, 0.2, 4e3/mm, 5e3/mm);
  expect("charge update propagates", mptValue(p,"absProb") == 0.5 &&
	 mptValue(p,"minKHPolaron") == 5e3/mm);

  // User polaron table wins and is not overwritten by later charge updates
  surf.FillPolaronMaterialPropertiesTable(0.9, 0.1, 1.0, 7e3/mm, 8e3/mm);
  surf.FillChargeMaterialPropertiesTable(0.05, 0.95, 0.0, 1e3/mm, 1e3/mm);
  expect("user polaron table kept", mptValue(p,"absProb") == 0.9 &&
	 mptValue(p,"specProb") == 1.0 && mptValue(p,"minKEPolaron") == 7e3/mm &&
	 mptValue(p,"minKHPolaron") == 8e3/mm);
  expect("charge table still updated", mptValue(q,"absProb") == 0.05);
}

int main(int argc, char* argv[]) {
  for (G4int i=1; i<argc; i++) {
    G4String arg = argv[i];
    if (arg == "-v" && i+1<argc) verbose = std::atoi(argv[++i]);
  }

  testParticles();
  testHelpers();
  testApplicability();
  testSurfaceProperty();

  G4cout << "testPolaronPlumbing: " << nfail << " failures" << G4endl;
  return nfail;
}
