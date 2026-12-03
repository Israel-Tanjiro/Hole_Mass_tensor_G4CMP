/***********************************************************************\
 * This software is licensed under the terms of the GNU General Public *
 * License version 3 or later. See G4CMP/LICENSE for the full license. *
\***********************************************************************/

/// \file sapphire/include/SapphireGun.hh
/// \brief Particle gun (/gun/...) or a "hit": e-h pairs and phonons from
///        G4CMPEnergyPartition at /gun/position.
//
// 20261203  I. Hernandez -- New

#ifndef SapphireGun_hh
#define SapphireGun_hh 1

#include "G4VUserPrimaryGeneratorAction.hh"

class G4ParticleGun;

class SapphireGun : public G4VUserPrimaryGeneratorAction {
public:
  SapphireGun();
  ~SapphireGun() override;
  void GeneratePrimaries(G4Event* evt) override;

private:
  G4ParticleGun* gun;
};

#endif	/* SapphireGun_hh */
