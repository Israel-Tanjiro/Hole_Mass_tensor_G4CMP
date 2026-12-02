/***********************************************************************\
 * This software is licensed under the terms of the GNU General Public *
 * License version 3 or later. See G4CMP/LICENSE for the full license. *
\***********************************************************************/

/// \file library/src/G4CMPTrappedChargeRegistry.cc
/// \brief Per-event list of trapped charges with a cell list.
//
// 20261202  I. Hernandez -- New class (trapped-charge registry).

#include "G4CMPTrappedChargeRegistry.hh"
#include "G4DynamicParticle.hh"
#include "G4Event.hh"
#include "G4EventManager.hh"
#include "G4Exception.hh"
#include "G4ExceptionSeverity.hh"
#include "G4Run.hh"
#include "G4RunManager.hh"
#include "G4SystemOfUnits.hh"
#include "G4Track.hh"
#include <cmath>


// One registry per thread

G4CMPTrappedChargeRegistry* G4CMPTrappedChargeRegistry::Instance() {
  static G4ThreadLocal G4CMPTrappedChargeRegistry* theRegistry = nullptr;
  if (!theRegistry) theRegistry = new G4CMPTrappedChargeRegistry;
  return theRegistry;
}

G4CMPTrappedChargeRegistry::G4CMPTrappedChargeRegistry()
  : runID(-1), eventID(-1), cellSize(10.*um) {;}


// Clear the list when the run or event changes (lazy, on every access)

void G4CMPTrappedChargeRegistry::CheckEvent() const {
  G4int irun = -1, ievt = -1;

  const G4RunManager* rm = G4RunManager::GetRunManager();
  const G4Run* run = rm ? rm->GetCurrentRun() : nullptr;
  if (run) irun = run->GetRunID();

  G4EventManager* em = G4EventManager::GetEventManager();
  const G4Event* evt = em ? em->GetConstCurrentEvent() : nullptr;
  if (evt) ievt = evt->GetEventID();

  if (irun != runID || ievt != eventID) {
    ClearData();
    runID = irun;
    eventID = ievt;
  }
}

void G4CMPTrappedChargeRegistry::ClearData() const {
  charges.clear();
  cells.clear();
}

void G4CMPTrappedChargeRegistry::Clear() {
  CheckEvent();
  ClearData();
}


// Register a trapped charge

size_t G4CMPTrappedChargeRegistry::Add(const G4Track& track) {
  return Add(track.GetPosition(), track.GetDynamicParticle()->GetCharge(),
	     track.GetGlobalTime(), track.GetVolume(), track.GetTrackID());
}

size_t G4CMPTrappedChargeRegistry::Add(const G4ThreeVector& pos,
				       G4double charge, G4double time,
				       const G4VPhysicalVolume* volume,
				       G4int trackID) {
  CheckEvent();
  charges.push_back({pos, charge, time, volume, trackID, true});
  Insert(charges.size()-1);
  return charges.size()-1;
}

void G4CMPTrappedChargeRegistry::Deactivate(size_t index) {
  CheckEvent();
  if (index < charges.size()) charges[index].active = false;
  else {
    G4Exception("G4CMPTrappedChargeRegistry::Deactivate", "Registry001",
		JustWarning, "Index out of range; nothing deactivated.");
  }
}


// Accessors

const G4CMPTrappedCharge&
G4CMPTrappedChargeRegistry::Get(size_t index) const {
  CheckEvent();
  return charges.at(index);
}

const std::vector<G4CMPTrappedCharge>&
G4CMPTrappedChargeRegistry::Charges() const {
  CheckEvent();
  return charges;
}

size_t G4CMPTrappedChargeRegistry::Size() const {
  CheckEvent();
  return charges.size();
}

size_t G4CMPTrappedChargeRegistry::NumberActive() const {
  CheckEvent();
  size_t n = 0;
  for (const auto& q: charges) if (q.active) n++;
  return n;
}


// Cell list: cubic cells of edge cellSize, keyed by packed integer indices

void G4CMPTrappedChargeRegistry::SetCellSize(G4double size) {
  if (size <= 0.) {
    G4Exception("G4CMPTrappedChargeRegistry::SetCellSize", "Registry002",
		JustWarning, "Cell size must be positive; unchanged.");
    return;
  }

  CheckEvent();
  cellSize = size;
  cells.clear();
  for (size_t i=0; i<charges.size(); i++) Insert(i);
}

G4long G4CMPTrappedChargeRegistry::CellIndex(G4double x) const {
  return static_cast<G4long>(std::floor(x/cellSize));
}

std::int64_t
G4CMPTrappedChargeRegistry::CellKey(G4long ix, G4long iy, G4long iz) const {
  // 21 bits per axis (offset binary): +-1e6 cells, +-10 m at 10 um
  const std::int64_t off = (1LL<<20), mask = (1LL<<21)-1;
  return ( ((ix+off) & mask) << 42 ) | ( ((iy+off) & mask) << 21 )
    | ((iz+off) & mask);
}

void G4CMPTrappedChargeRegistry::Insert(size_t index) {
  const G4ThreeVector& p = charges[index].position;
  cells[CellKey(CellIndex(p.x()), CellIndex(p.y()), CellIndex(p.z()))]
    .push_back(index);
}

void G4CMPTrappedChargeRegistry::FindNear(const G4ThreeVector& pos,
					  G4double R,
					  std::vector<size_t>& found,
					  const G4VPhysicalVolume* volume) const {
  CheckEvent();
  if (charges.empty() || R < 0.) return;

  const G4double R2 = R*R;

  // Few charges or a search wider than the populated cells: scan directly
  const G4long nspan = static_cast<G4long>(std::ceil(R/cellSize));
  const G4double ncellsBox = std::pow(2.*nspan+1., 3);
  if (ncellsBox >= static_cast<G4double>(cells.size())) {
    for (size_t i=0; i<charges.size(); i++) {
      const G4CMPTrappedCharge& q = charges[i];
      if (!q.active || (volume && q.volume != volume)) continue;
      if ((q.position-pos).mag2() <= R2) found.push_back(i);
    }
    return;
  }

  const G4long ix0 = CellIndex(pos.x()), iy0 = CellIndex(pos.y()),
    iz0 = CellIndex(pos.z());

  for (G4long ix=ix0-nspan; ix<=ix0+nspan; ix++) {
    for (G4long iy=iy0-nspan; iy<=iy0+nspan; iy++) {
      for (G4long iz=iz0-nspan; iz<=iz0+nspan; iz++) {
	auto cell = cells.find(CellKey(ix, iy, iz));
	if (cell == cells.end()) continue;
	for (size_t i: cell->second) {
	  const G4CMPTrappedCharge& q = charges[i];
	  if (!q.active || (volume && q.volume != volume)) continue;
	  if ((q.position-pos).mag2() <= R2) found.push_back(i);
	}
      }
    }
  }
}
