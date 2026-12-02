/***********************************************************************\
 * This software is licensed under the terms of the GNU General Public *
 * License version 3 or later. See G4CMP/LICENSE for the full license. *
\***********************************************************************/

/// \file library/include/G4CMPTrappedChargeRegistry.hh
/// \brief Per-event list of trapped charges (self-trapped hole polarons,
///        carriers caught by impurity traps), with a cell list for
///        neighbour searches.
///
/// Geant4 tracks one particle at a time, so a charge that has stopped
/// (trapped) is no longer a live track when later carriers move.  This
/// registry keeps its position, signed charge, time and crystal volume for
/// the rest of the event, for the Coulomb field on moving polarons, for
/// recombination (capture deactivates an entry) and for the Shockley-Ramo
/// readout.
///
/// One instance per thread (G4ThreadLocal).  The list is cleared
/// automatically when the run or event ID changes, so no user action is
/// required.  Positions are global coordinates.
//
// 20261202  I. Hernandez -- New class (trapped-charge registry).

#ifndef G4CMPTrappedChargeRegistry_hh
#define G4CMPTrappedChargeRegistry_hh 1

#include "globals.hh"
#include "G4ThreeVector.hh"
#include <cstdint>
#include <unordered_map>
#include <vector>

class G4Track;
class G4VPhysicalVolume;


struct G4CMPTrappedCharge {
  G4ThreeVector position;		// Global coordinates
  G4double charge;			// Signed, Geant4 units (e.g. +eplus)
  G4double time;			// Global time of trapping
  const G4VPhysicalVolume* volume;	// Crystal containing the charge
  G4int trackID;			// Track that trapped
  G4bool active;			// false after capture (recombination)
};


class G4CMPTrappedChargeRegistry {
public:
  static G4CMPTrappedChargeRegistry* Instance();	// Per thread

  // Register a trapped charge; returns its index.  The track version takes
  // position, time, volume and charge from the track.
  size_t Add(const G4Track& track);
  size_t Add(const G4ThreeVector& pos, G4double charge, G4double time,
	     const G4VPhysicalVolume* volume, G4int trackID=-1);

  // Mark an entry inactive (e.g. captured); it stays in the list
  void Deactivate(size_t index);

  // Active entries in 'volume' (null = any) within distance R of pos,
  // appended to 'found' as indices.  Uses the cell list.
  void FindNear(const G4ThreeVector& pos, G4double R,
		std::vector<size_t>& found,
		const G4VPhysicalVolume* volume=nullptr) const;

  const G4CMPTrappedCharge& Get(size_t index) const;
  const std::vector<G4CMPTrappedCharge>& Charges() const;
  size_t Size() const;			// All entries, active or not
  size_t NumberActive() const;

  void Clear();				// Also done automatically per event

  // Cell edge length; rebuilds the cell list.  Default 10 um.
  void SetCellSize(G4double size);
  G4double GetCellSize() const { return cellSize; }

private:
  G4CMPTrappedChargeRegistry();
  ~G4CMPTrappedChargeRegistry() {;}
  G4CMPTrappedChargeRegistry(const G4CMPTrappedChargeRegistry&) = delete;
  G4CMPTrappedChargeRegistry& operator=(const G4CMPTrappedChargeRegistry&) = delete;

  void CheckEvent() const;		// Clear if run/event changed
  std::int64_t CellKey(G4long ix, G4long iy, G4long iz) const;
  G4long CellIndex(G4double x) const;
  void Insert(size_t index);
  void ClearData() const;

  mutable std::vector<G4CMPTrappedCharge> charges;
  mutable std::unordered_map<std::int64_t, std::vector<size_t> > cells;
  mutable G4int runID, eventID;
  G4double cellSize;
};

#endif	/* G4CMPTrappedChargeRegistry_hh */
