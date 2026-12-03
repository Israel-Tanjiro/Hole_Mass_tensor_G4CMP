/***********************************************************************\
 * This software is licensed under the terms of the GNU General Public *
 * License version 3 or later. See G4CMP/LICENSE for the full license. *
\***********************************************************************/

/// \file sapphire/src/SapphireGun.cc
//
// 20261203  I. Hernandez -- New

#include "SapphireGun.hh"
#include "SapphireConfig.hh"
#include "G4CMPDriftElectron.hh"
#include "G4CMPEnergyPartition.hh"
#include "G4Event.hh"
#include "G4ParticleGun.hh"
#include "G4RandomDirection.hh"
#include "G4SystemOfUnits.hh"
#include "Randomize.hh"
#include <vector>

SapphireGun::SapphireGun() : gun(new G4ParticleGun(1)) {
  gun->SetParticleDefinition(G4CMPDriftElectron::Definition());
  gun->SetParticleEnergy(1.*eV);
  gun->SetParticlePosition(G4ThreeVector());
  gun->SetParticleMomentumDirection(G4ThreeVector(0,0,1));
}

SapphireGun::~SapphireGun() { delete gun; }

void SapphireGun::GeneratePrimaries(G4Event* evt) {
  const SapphireConfig* cfg = SapphireConfig::Instance();

  if (cfg->gunMode == "hit") {		// Ionization at the gun position
    // Charges spread over a Gaussian cloud (sigma per axis), one position
    // per primary: a point deposit puts all holes on one site
    const G4ThreeVector x0 = gun->GetParticlePosition();
    G4CMPEnergyPartition part(x0);
    part.Ionization(cfg->hitEnergy);
    std::vector<G4ThreeVector> pos(4096, x0);
    if (cfg->hitSigma > 0.) for (G4ThreeVector& p: pos)
      p += cfg->hitSigma*G4ThreeVector(G4RandGauss::shoot(), G4RandGauss::shoot(),
				       G4RandGauss::shoot());
    part.GetPrimaries(evt, pos, gun->GetParticleTime());
    return;
  }

  if (cfg->isotropic) gun->SetParticleMomentumDirection(G4RandomDirection());
  gun->GeneratePrimaryVertex(evt);
}
