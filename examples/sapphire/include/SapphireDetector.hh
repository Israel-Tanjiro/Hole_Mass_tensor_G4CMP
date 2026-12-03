/***********************************************************************\
 * This software is licensed under the terms of the GNU General Public *
 * License version 3 or later. See G4CMP/LICENSE for the full license. *
\***********************************************************************/

/// \file sapphire/include/SapphireDetector.hh
/// \brief Sapphire slab between two aluminum electrodes, uniform field.
//
// 20261203  I. Hernandez -- New

#ifndef SapphireDetector_hh
#define SapphireDetector_hh 1

#include "G4ElectroMagneticField.hh"
#include "G4VUserDetectorConstruction.hh"

class G4LogicalVolume;
class G4VPhysicalVolume;

// Uniform field read from SapphireConfig at every call, so /sapphire/fieldVcm
// takes effect between runs without rebuilding the geometry

class SapphireField : public G4ElectroMagneticField {
public:
  void GetFieldValue(const G4double*, G4double* f) const override;
  G4bool DoesFieldChangeEnergy() const override { return true; }
};

class SapphireDetector : public G4VUserDetectorConstruction {
public:
  G4VPhysicalVolume* Construct() override;
  G4LogicalVolume* GetCrystal() const { return xtalLV; }

private:
  G4LogicalVolume* xtalLV = nullptr;
};

#endif	/* SapphireDetector_hh */
