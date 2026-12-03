/***********************************************************************\
 * This software is licensed under the terms of the GNU General Public *
 * License version 3 or later. See G4CMP/LICENSE for the full license. *
\***********************************************************************/

/// \file sapphire/g4cmpSapphire.cc
/// \brief Main program of the G4CMP/sapphire example: electrons, holes and
///        polarons in a sapphire slab between two electrodes.
///
/// Usage: g4cmpSapphire [macro]   (no macro: interactive session, vis)
//
// 20261203  I. Hernandez -- New

#include "G4RunManager.hh"
#include "G4UIExecutive.hh"
#include "G4UImanager.hh"
#include "G4VisExecutive.hh"

#include "G4CMPConfigManager.hh"
#include "G4CMPPhysicsList.hh"
#include "SapphireActions.hh"
#include "SapphireConfig.hh"
#include "SapphireDetector.hh"

int main(int argc, char** argv) {
  G4UIExecutive* ui = (argc == 1) ? new G4UIExecutive(argc, argv) : nullptr;

  G4RunManager* runManager = new G4RunManager;
  runManager->SetUserInitialization(new SapphireDetector);
  G4VUserPhysicsList* physics = new G4CMPPhysicsList;
  physics->SetCuts();
  runManager->SetUserInitialization(physics);
  runManager->SetUserInitialization(new SapphireActionInitialization);

  // Create configuration managers so that their macro commands exist
  G4CMPConfigManager::Instance();
  SapphireConfig::Instance();

  G4VisManager* visManager = new G4VisExecutive("quiet");
  visManager->Initialize();

  G4UImanager* UImanager = G4UImanager::GetUIpointer();
  if (ui) {
    UImanager->ApplyCommand("/control/execute macros/vis.mac");
    ui->SessionStart();
    delete ui;
  } else {
    UImanager->ApplyCommand(G4String("/control/execute ") + argv[1]);
  }

  delete visManager;
  delete runManager;
  return 0;
}
