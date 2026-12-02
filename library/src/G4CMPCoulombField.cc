/***********************************************************************\
 * This software is licensed under the terms of the GNU General Public *
 * License version 3 or later. See G4CMP/LICENSE for the full license. *
\***********************************************************************/

/// \file library/src/G4CMPCoulombField.cc
/// \brief Local-coordinate field wrapper plus trapped-charge Coulomb field.
//
// 20261202  I. Hernandez -- New class (trapped-charge Coulomb field).

#include "G4CMPCoulombField.hh"
#include "G4CMPConfigManager.hh"
#include "G4CMPTrappedChargeRegistry.hh"
#include "G4LatticePhysical.hh"
#include "G4PhysicalConstants.hh"
#include "G4SystemOfUnits.hh"
#include <cfloat>
#include <cmath>


G4CMPCoulombField::G4CMPCoulombField(const G4ElectroMagneticField* theField)
  : G4CMPLocalElectroMagField(theField), lattice(nullptr), volume(nullptr),
    enabled(false), epsPerp(1.), epsPar(1.), sqrtDet(1.), epsBar(1.), rCap(0.),
    rCut(DBL_MAX) {;}

void G4CMPCoulombField::SetTransforms(const G4AffineTransform& lToG) {
  G4CMPLocalElectroMagField::SetTransforms(lToG);
  l2g = g2l = lToG;
  g2l.Invert();
}


// Cutoff: configured value, else 3 r_c(T) with a 10 um floor

G4double G4CMPCoulombField::ComputeCutoff(const G4LatticePhysical* lat) {
  const G4double cfg = G4CMPConfigManager::GetCoulombCutoff();
  if (cfg > 0.) return cfg;
  if (!lat) return DBL_MAX;

  const G4double kT = k_Boltzmann * lat->GetTemperature();
  if (kT <= 0.) return DBL_MAX;			// T = 0: all charges

  const G4double rc = eplus*eplus / (4.*pi*epsilon0*lat->GetPermittivity()*kT);
  return std::max(3.*rc, 10.*um);
}


// Per-track configuration from G4CMPFieldManager

void G4CMPCoulombField::SetTrappedCharges(const G4LatticePhysical* lat,
					  const G4VPhysicalVolume* vol,
					  G4bool enable) {
  enabled = (enable && lat && vol);
  volume = vol;

  if (lat != lattice) {
    lattice = lat;
    if (lattice) {
      epsPerp = lattice->GetPermittivityPerp();
      epsPar = lattice->GetPermittivityPar();
      sqrtDet = epsPerp*std::sqrt(epsPar);
      epsBar = lattice->GetPermittivity();
      rCap = lattice->GetCaptureRadius();
    }
  }
  if (!lattice) return;

  rCut = ComputeCutoff(lattice);	// Config may change between runs

  // Cell size matched to the search radius: at most 3^3 cells per search
  G4CMPTrappedChargeRegistry* reg = G4CMPTrappedChargeRegistry::Instance();
  const G4double rs = SearchRadius();
  if (rs < DBL_MAX && reg->GetCellSize() != rs) reg->SetCellSize(rs);
}

G4double G4CMPCoulombField::SearchRadius() const {
  if (rCut >= DBL_MAX) return DBL_MAX;
  return rCut*std::sqrt(std::max(epsPerp, epsPar)/epsBar);
}

G4double
G4CMPCoulombField::DistanceToCapture(const G4ThreeVector& rGlobal) const {
  const G4double d = Rho(rGlobal) - rCap;
  return (d > 0.) ? d*std::sqrt(std::min(epsPerp, epsPar)/epsBar) : 0.;
}

G4double G4CMPCoulombField::Rho(const G4ThreeVector& rGlobal) const {
  if (!lattice) return rGlobal.mag();
  return std::sqrt(epsBar*Metric(ToLattice(rGlobal)));
}


// Frame changes: global -> solid-local -> lattice, and back

G4ThreeVector G4CMPCoulombField::ToLattice(const G4ThreeVector& vGlobal) const {
  G4ThreeVector v = g2l.TransformAxis(vGlobal);
  lattice->RotateToLattice(v);
  return v;
}

G4ThreeVector G4CMPCoulombField::ToGlobal(const G4ThreeVector& vLattice) const {
  G4ThreeVector v = vLattice;
  lattice->RotateToSolid(v);
  return l2g.TransformAxis(v);
}

G4double G4CMPCoulombField::Metric(const G4ThreeVector& r) const {
  return (r.x()*r.x() + r.y()*r.y())/epsPerp + r.z()*r.z()/epsPar;
}


// Single charge; r = field point - charge position (global)

G4ThreeVector G4CMPCoulombField::ChargeField(G4double q,
					     const G4ThreeVector& rGlobal) const {
  G4ThreeVector r = ToLattice(rGlobal);
  G4double s2 = Metric(r);
  if (s2 <= 0.) return G4ThreeVector();			// Direction undefined

  const G4double rho = std::sqrt(epsBar*s2);
  if (rho >= rCut) return G4ThreeVector();		// Beyond cutoff
  const G4double rhoHold = 0.5*rCap;			// Safety only
  if (rho < rhoHold) { r *= rhoHold/rho; s2 = Metric(r); }

  const G4ThreeVector u(r.x()/epsPerp, r.y()/epsPerp, r.z()/epsPar);
  const G4double coef = q / (4.*pi*epsilon0*sqrtDet*s2*std::sqrt(s2));
  return ToGlobal(coef*u);
}

G4double G4CMPCoulombField::ChargePotential(G4double q,
					    const G4ThreeVector& rGlobal) const {
  // V(r) - V(rho = R_cut); constant (V at rho = r_cap/2) below r_cap/2
  const G4ThreeVector r = ToLattice(rGlobal);
  const G4double rho = std::sqrt(epsBar*Metric(r));
  if (rho >= rCut) return 0.;

  // Single-charge potential written in rho: q sqrt(epsBar)/(4pi eps0 sqrtDet rho)
  const G4double k = q*std::sqrt(epsBar) / (4.*pi*epsilon0*sqrtDet);
  const G4double rhoEff = std::max(rho, 0.5*rCap);
  return k/rhoEff - (rCut < DBL_MAX ? k/rCut : 0.);
}


// Sums over the registry

G4ThreeVector
G4CMPCoulombField::GetTrappedChargeField(const G4ThreeVector& gpos) const {
  G4ThreeVector E;
  if (!lattice || !volume) return E;

  const G4CMPTrappedChargeRegistry* reg = G4CMPTrappedChargeRegistry::Instance();
  nearBuf.clear();
  reg->FindNear(gpos, SearchRadius(), nearBuf, volume);
  for (size_t i: nearBuf) {
    const G4CMPTrappedCharge& q = reg->Get(i);
    E += ChargeField(q.charge, gpos - q.position);
  }
  return E;
}

G4double
G4CMPCoulombField::GetTrappedChargePotential(const G4ThreeVector& gpos) const {
  G4double V = 0.;
  if (!lattice || !volume) return V;

  const G4CMPTrappedChargeRegistry* reg = G4CMPTrappedChargeRegistry::Instance();
  nearBuf.clear();
  reg->FindNear(gpos, SearchRadius(), nearBuf, volume);
  for (size_t i: nearBuf) {
    const G4CMPTrappedCharge& q = reg->Get(i);
    V += ChargePotential(q.charge, gpos - q.position);
  }
  return V;
}


// Field call from the equation of motion

void G4CMPCoulombField::GetFieldValue(const G4double Point[4],
				      G4double *BEfield) const {
  G4CMPLocalElectroMagField::GetFieldValue(Point, BEfield);
  if (!enabled) return;

  const G4ThreeVector E =
    GetTrappedChargeField(G4ThreeVector(Point[0], Point[1], Point[2]));
  BEfield[3] += E.x();
  BEfield[4] += E.y();
  BEfield[5] += E.z();
}
