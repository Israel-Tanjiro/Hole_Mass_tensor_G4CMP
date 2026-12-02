// testHoleMassTensor: Check hole mass tensor and hole kinematic maps
//
// Usage: testHoleMassTensor [-v N]
//
// Options: -v N	Set verbosity to N: 1 = print failures, 2 = print all
//
// Tests (return value = number of failures):
//  1. Isotropic tensor: hole maps equal free-particle kinematics with m_h.
//  2. Hole maps equal the electron maps for the same tensor, one valley
//     with identity rotation (same convention as upstream electrons).
//  3. Anisotropic tensor: round trips P<->V, P<->K, P<->P_Q, Ekin<->P.
//  4. Group velocity: v = (1/hbar) dE/dk by central finite differences.
//  5. Non-relativistic limit: E = 1/2 v.M.v and hbar k = M.v.
//  6. Reader: 'hmass_tensor' line, conductivity mass, Dump() round trip.
//  7. Physical lattice: maps commute with the (hkl) orientation.
//
// 20261201  I. Hernandez

#include "globals.hh"
#include "G4LatticeLogical.hh"
#include "G4LatticePhysical.hh"
#include "G4LatticeReader.hh"
#include "G4PhysicalConstants.hh"
#include "G4SystemOfUnits.hh"
#include "G4ThreeVector.hh"
#include "Randomize.hh"
#include <cfloat>
#include <cmath>
#include <fstream>
#include <sstream>
#include <string>
#include <unistd.h>

namespace {
  G4int verbose = 0;
  G4int nfail = 0;
  const G4double mE = electron_mass_c2/c_squared;

  void check(const G4String& what, G4double got, G4double want,
	     G4double rtol=1e-9) {
    G4double scale = std::max(std::fabs(want), 1e-300);
    G4bool bad = !(std::fabs(got-want) <= rtol*scale);
    if (bad) nfail++;
    if (verbose>1 || (verbose && bad)) {
      G4cout << (bad ? "FAIL " : "ok   ") << what << " got " << got
	     << " want " << want << " rel " << std::fabs(got-want)/scale
	     << G4endl;
    }
  }

  void checkVec(const G4String& what, const G4ThreeVector& got,
		const G4ThreeVector& want, G4double rtol=1e-9) {
    G4double scale = std::max(want.mag(), 1e-300);
    G4bool bad = !((got-want).mag() <= rtol*scale);
    if (bad) nfail++;
    if (verbose>1 || (verbose && bad)) {
      G4cout << (bad ? "FAIL " : "ok   ") << what << " got " << got
	     << " want " << want << " rel " << (got-want).mag()/scale
	     << G4endl;
    }
  }

  G4ThreeVector randomDir() {
    G4double cth = 2.*G4UniformRand()-1., phi = twopi*G4UniformRand();
    G4double sth = std::sqrt(1.-cth*cth);
    return G4ThreeVector(sth*std::cos(phi), sth*std::sin(phi), cth);
  }

  // Momentum for a given kinetic energy along a direction (hole maps)
  G4ThreeVector holeP(const G4LatticeLogical& lat, G4double E) {
    return lat.MapEkintoP_hole(randomDir(), E);
  }
}

// 1. Isotropic tensor reduces to free-particle kinematics

void testIsotropic() {
  G4LatticeLogical lat("iso");
  lat.SetHoleMass(0.35*mE);
  if (lat.HasHoleMassTensor()) {
    nfail++; G4cout << "FAIL isotropic lattice reports anisotropic tensor\n";
  }
  check("iso: conductivity mass", lat.GetHoleMass(), 0.35*mE);

  G4double mc2 = lat.GetHoleMass()*c_squared;
  for (G4double E : {1e-6*eV, 1e-3*eV, 0.06*eV, 1.*eV, 10.*eV}) {
    G4ThreeVector p = holeP(lat, E);
    G4double Etot = std::sqrt(p.mag2() + mc2*mc2);
    check("iso: |p|(E) free particle", p.mag(),
	  std::sqrt(E*E + 2.*E*mc2));
    check("iso: Ekin(p)", lat.MapPtoEkin_hole(p), E);
    check("iso: Ekin(p) = p^2/(Etot+mc2)", lat.MapPtoEkin_hole(p),
	  p.mag2()/(Etot+mc2));
    checkVec("iso: v(p) = p c^2/Etot", lat.MapPtoV_hole(p),
	     p*c_light/Etot);
    checkVec("iso: k(p) = p/hbarc", lat.MapPtoK_hole(p), p/hbarc);
    check("iso: effective mass", lat.GetHoleEffectiveMass(p),
	  lat.GetHoleMass(), 1e-6);
  }
}

// 2. Hole maps match electron maps for identical tensor, identity valley

void testMatchesElectron(G4double mx, G4double my, G4double mz) {
  G4LatticeLogical lat("match");
  lat.SetMassTensor(mx, my, mz);
  lat.AddValley(0., 0., 0.);		// Identity rotation
  lat.SetHoleMassTensor(mx, my, mz);

  check("match: scalar masses", lat.GetHoleMass(), lat.GetElectronMass());

  for (G4int i=0; i<20; i++) {
    G4double E = std::pow(10., -6.+6.*G4UniformRand())*eV;
    G4ThreeVector dir = randomDir();
    G4ThreeVector pe = lat.MapEkintoP(0, dir, E);
    // Electron MapPtoEkin keeps sqrt(b+mc2^2)-mc2 (relative error ~eps*mc2/E)
    G4double etol = 1e-9 + 50.*DBL_EPSILON*lat.GetElectronMass()*c_squared/E;
    checkVec("match: EkintoP", lat.MapEkintoP_hole(dir, E), pe);
    check("match: PtoEkin", lat.MapPtoEkin_hole(pe), lat.MapPtoEkin(0, pe), etol);
    checkVec("match: PtoV", lat.MapPtoV_hole(pe), lat.MapPtoV_el(0, pe), etol);
    G4ThreeVector v = lat.MapPtoV_el(0, pe);
    checkVec("match: VtoP", lat.MapV_holeToP(v), lat.MapV_elToP(0, v));
    checkVec("match: PtoK", lat.MapPtoK_hole(pe), lat.MapPtoK(0, pe));
    G4ThreeVector k = lat.MapPtoK(0, pe);
    checkVec("match: KtoP", lat.MapKtoP_hole(k), lat.MapKtoP(0, k));
    checkVec("match: HV", lat.HoleEllipsoidalToSpherical(pe),
	     lat.EllipsoidalToSphericalTranformation(0, pe));
    check("match: eff. mass", lat.GetHoleEffectiveMass(pe),
	  lat.GetElectronEffectiveMass(0, pe), etol);
  }
}

// 3-5. Anisotropic tensor: round trips, group velocity, NR limit

void testAnisotropic(G4double mx, G4double my, G4double mz) {
  G4LatticeLogical lat("aniso");
  lat.SetHoleMassTensor(mx, my, mz);

  if (!lat.HasHoleMassTensor()) {
    nfail++; G4cout << "FAIL anisotropic lattice reports isotropic tensor\n";
  }
  check("aniso: conductivity mass", lat.GetHoleMass(),
	3./(1./mx + 1./my + 1./mz)*mE);

  const G4RotationMatrix& M = lat.GetHoleMassTensor();

  for (G4int i=0; i<20; i++) {
    G4double E = std::pow(10., -6.+6.*G4UniformRand())*eV;  // 1 ueV - 1 eV
    G4ThreeVector p = holeP(lat, E);

    // 3. Round trips
    check("aniso: Ekin(EkintoP)", lat.MapPtoEkin_hole(p), E, 1e-8);
    G4ThreeVector v = lat.MapPtoV_hole(p);
    checkVec("aniso: P->V->P", lat.MapV_holeToP(v), p, 1e-8);
    checkVec("aniso: P->K->P", lat.MapKtoP_hole(lat.MapPtoK_hole(p)), p);
    checkVec("aniso: P->P_Q->P",
	     lat.MapP_QToP_hole(lat.MapPToP_Q_hole(p)), p);
    check("aniso: Ekin(V)", lat.MapV_holeToEkin(v), E, 1e-8);
    check("aniso: Ekin(P_Q)",
	  lat.MapP_QtoEkin_hole(lat.MapPToP_Q_hole(p)), E, 1e-8);
    checkVec("aniso: HV round trip",
	     lat.HoleSphericalToEllipsoidal(lat.HoleEllipsoidalToSpherical(p)),
	     p);

    // 4. Group velocity v = (1/hbar) grad_k E, central differences in k
    G4ThreeVector k = lat.MapPtoK_hole(p);
    G4double h = 1e-4*k.mag();
    G4ThreeVector grad;
    for (G4int a=0; a<3; a++) {
      G4ThreeVector dk; dk[a] = h;
      G4double Ep = lat.MapPtoEkin_hole(lat.MapKtoP_hole(k+dk));
      G4double Em = lat.MapPtoEkin_hole(lat.MapKtoP_hole(k-dk));
      grad[a] = (Ep-Em)/(2.*h);
    }
    G4ThreeVector vgroup = grad/hbar_Planck;
    checkVec("aniso: v = dE/(hbar dk)", v, vgroup, 1e-6);

    // 5. Non-relativistic limit (E << m c^2): E = 1/2 v.M.v, hbar k = M.v
    G4ThreeVector Mv = M*v;
    check("aniso: E = 1/2 v.M.v", E, 0.5*v.dot(Mv), 1e-5);
    checkVec("aniso: hbar k = M.v", k*hbar_Planck, Mv, 1e-5);
  }
}

// 6. Reader and Dump() round trip

void testReader() {
  char tmpl[] = "/tmp/hmtXXXXXX";
  if (!mkdtemp(tmpl)) { nfail++; G4cout << "FAIL mkdtemp\n"; return; }
  std::string cfg = std::string(tmpl) + "/config.txt";
  {
    std::ofstream f(cfg);
    f << "# test lattice\n"
      << "cubic 5.0 Ang\n"
      << "stiffness 1 1 100 GPa\nstiffness 1 2 50 GPa\nstiffness 4 4 40 GPa\n"
      << "hmass_tensor 0.36 6.3 6.3\t# per m(electron)\n"
      << "emass 0.4 0.4 0.4\n";
  }

  G4LatticeReader reader;
  G4LatticeLogical* lat = reader.MakeLattice(cfg);
  if (!lat) { nfail++; G4cout << "FAIL reader returned null\n"; return; }

  const G4RotationMatrix& M = lat->GetHoleMassTensor();
  check("reader: mxx", M.xx()/mE, 0.36);
  check("reader: myy", M.yy()/mE, 6.3);
  check("reader: mzz", M.zz()/mE, 6.3);
  check("reader: m_cond", lat->GetHoleMass()/mE,
	3./(1./0.36 + 2./6.3));

  std::ostringstream os;
  lat->Dump(os);
  G4bool found = (os.str().find("hmass_tensor 0.36 6.3 6.3") !=
		  std::string::npos);
  if (!found) {
    nfail++;
    G4cout << "FAIL Dump() lacks hmass_tensor line:\n" << os.str() << G4endl;
  } else if (verbose>1) G4cout << "ok   Dump() writes hmass_tensor" << G4endl;

  // Scalar hmass still gives isotropic tensor
  std::string cfg2 = std::string(tmpl) + "/config2.txt";
  { std::ofstream f(cfg2);
    f << "cubic 5.0 Ang\nstiffness 1 1 100 GPa\nstiffness 1 2 50 GPa\n"
      << "stiffness 4 4 40 GPa\nhmass 0.35\n"; }
  G4LatticeLogical* lat2 = reader.MakeLattice(cfg2);
  if (lat2) {
    check("reader: scalar hmass", lat2->GetHoleMass()/mE, 0.35);
    if (lat2->HasHoleMassTensor()) {
      nfail++; G4cout << "FAIL scalar hmass gave anisotropic tensor\n";
    }
  } else { nfail++; G4cout << "FAIL reader (scalar) returned null\n"; }

  delete lat; delete lat2;
  std::remove(cfg.c_str()); std::remove(cfg2.c_str()); rmdir(tmpl);
}

// 7. Physical lattice: map(local) == R^-1 map_lattice(R local)

void testPhysical() {
  G4LatticeLogical lat("phys");
  lat.SetHoleMassTensor(0.36, 6.3, 6.3);

  for (auto hkl : {std::vector<G4int>{0,0,1}, {1,1,0}, {1,1,1}, {2,-1,3}}) {
    G4LatticePhysical phys(&lat, hkl[0], hkl[1], hkl[2], 30.*deg);
    for (G4int i=0; i<5; i++) {
      G4double E = std::pow(10., -4.+3.*G4UniformRand())*eV;
      G4ThreeVector dir = randomDir();
      G4ThreeVector p = phys.MapEkintoP_hole(dir, E);
      check("phys: Ekin(EkintoP)", phys.MapPtoEkin_hole(p), E, 1e-8);

      G4ThreeVector pl = p; phys.RotateToLattice(pl);
      G4ThreeVector vl = lat.MapPtoV_hole(pl); phys.RotateToSolid(vl);
      checkVec("phys: V commutes with rotation", phys.MapPtoV_hole(p), vl);
      check("phys: Ekin rotation invariant", phys.MapPtoEkin_hole(p),
	    lat.MapPtoEkin_hole(pl));
      checkVec("phys: P->V->P", phys.MapV_holeToP(phys.MapPtoV_hole(p)), p,
	       1e-8);
      checkVec("phys: HV round trip",
	       phys.HoleSphericalToEllipsoidal(phys.HoleEllipsoidalToSpherical(p)),
	       p);
    }
  }
}

int main(int argc, char* argv[]) {
  for (G4int i=1; i<argc; i++) {
    G4String arg = argv[i];
    if (arg == "-v" && i+1<argc) verbose = std::atoi(argv[++i]);
  }

  testIsotropic();
  testMatchesElectron(1.588, 0.081, 0.081);	// Ge electron valley
  testMatchesElectron(0.36, 6.3, 6.3);
  testAnisotropic(0.36, 6.3, 6.3);
  testAnisotropic(6.3, 6.3, 0.36);
  testAnisotropic(0.5, 1.0, 2.0);
  testReader();
  testPhysical();

  G4cout << "testHoleMassTensor: " << nfail << " failures" << G4endl;
  return nfail;
}
