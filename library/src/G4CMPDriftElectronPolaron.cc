/***********************************************************************\
 * This software is licensed under the terms of the GNU General Public *
 * License version 3 or later. See G4CMP/LICENSE for the full license. *
\***********************************************************************/

/// \file library/src/G4CMPDriftElectronPolaron.cc
/// \brief Definition of the G4CMPDriftElectronPolaron particle class
//
// 20261201  I. Hernandez -- Ported from es-polaron-plumbing (ee572328).
//		Mass 0.300 m_e: sapphire electron polaron, Heinz et al.,
//		PRL 90, 247401 (band mass 0.25 m_e, "equivalently 0.3 m_e";
//		= 0.25 (1 + alpha_eff/6), alpha_eff = 1.21).  Material
//		specific: to be made configurable (sweep 0.29-0.32).

#include "G4CMPDriftElectronPolaron.hh"
#include "G4ParticleTable.hh"
#include "G4PhysicalConstants.hh"
#include "G4SystemOfUnits.hh"

G4CMPDriftElectronPolaron* G4CMPDriftElectronPolaron::theInstance = 0;

G4CMPDriftElectronPolaron* G4CMPDriftElectronPolaron::Definition() {
  if (theInstance != 0) return theInstance;

  // Search in particle table
  const G4String name = "G4CMPDriftElectronPolaron";
  G4ParticleTable* pTable = G4ParticleTable::GetParticleTable();
  G4ParticleDefinition* anInstance = pTable->FindParticle(name);

  if (anInstance == 0) {
    // create particle
    //
    //    Arguments for constructor are as follows
    //               name             mass          width         charge
    //             2*spin           parity  C-conjugation
    //          2*Isospin       2*Isospin3       G-parity
    //               type    lepton number  baryon number   PDG encoding
    //             stable         lifetime    decay table
    //             shortlived      subType    anti_encoding
    anInstance = new G4ParticleDefinition(
                 name,  0.300*electron_mass_c2,       0.0*MeV,    -1.*eplus,
                    1,               0,             0,
                    0,               0,             0,
             "lepton",               0,             0,             0,
                 true,             0.0,          NULL,
                false, "G4CMPDriftElectronPolaron",             0
    );
  }

  theInstance = reinterpret_cast<G4CMPDriftElectronPolaron*>(anInstance);
  return theInstance;
}

G4CMPDriftElectronPolaron* G4CMPDriftElectronPolaron::G4CMPDriftElectronPolaronDefinition() {
  return Definition();
}
