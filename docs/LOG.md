# Log
One entry per working session or overnight run: date, who, what changed, tests, results, open questions.

## 2026-12-01 - audit and step 0 (with Claude)
- Audited the three source trees and the install prefix (see PLAN.md, "Where things stand").
- Found that the V3 processes are never registered; V1 PolaronFormation + Ge intervalley is what runs.
- Created docs/ (PLAN, DECISIONS, LOG); archived the "Polaron Downconversion" notes folder in docs/history/notes with an index.
- Saved G4CMP_Electron_Sapphire uncommitted work on branch es-polaron-plumbing (that repo).
- Latest upstream tag: g4cmp-V10-07-01. This repo is based on V10-01-01.
- docs/ is not committed yet; commit it on the new clean branch.

## 2026-12-01 (evening) - Step 1.1-1.3: clean branch, Geant4 11 build, hole mass tensor (with Claude)
- Built Geant4 11.3.2 from source (MT, no Qt/OpenGL/GDML) in the cloud workspace; data: ENSDFSTATE3.0 only (conda-forge package). G4 11 needs it whenever G4GenericIon exists (G4CMPPhysics defines it): without it, abort PART70000.
- Upstream g4cmp-V10-07-01 builds clean (0 warnings). Examples: g4cmpPhonon single.mac (100 events, 366 hits), g4cmpCharge fast.mac (400 hits) and single.mac run without exceptions. g4cmpIonize not run (needs G4EMLOW etc.).
- Upstream unit-test baseline (pristine tag): testHVtransform exit 53 (expects |HV(v)| = |v|, false for anisotropic tensors), testCrystalGroup 0, latticeVecs 0; testFanoFactor/testTemperature/testSolidUtils exit 1 = usage message.
- Branch polaron-v10-07 (from g4cmp-V10-07-01):
  - 8bc1a715 docs/ (97 files; .DS_Store dropped) + build/ in .gitignore.
  - aac1d46b hole mass tensor: hmass_tensor keyword, hole maps in G4LatticeLogical/Physical, tests/testHoleMassTensor.
- Reviewed V1 hole code before porting; found the c_light factor missing in MapPtoV_hole/MapV_holeToP, mixed momentum conventions, double rotation in G4LatticePhysical (see DECISIONS). Re-implemented instead of porting.
- Tests: testHoleMassTensor 1062 checks, 0 failures (isotropic limit, equality with electron maps for the same tensor, round trips, v = dE/(hbar dk), NR limit, reader/Dump, physical rotations). First run exposed the ueV cancellation in sqrt(b+mc2^2)-mc2; fixed for holes.
- Regression vs pristine tag: phonon_hits.csv and charge_hits.txt (fast.mac, single.mac; 200 e- + 200 h+) bit-identical; testHVtransform still 53, latticeVecs output identical.
- Note: the Ge values in V3's CrystalMaps/Al2O3/config.txt (epsilon 16.2, intervalley, EDELWEISS) are uncommitted working-tree edits on v3-full-polaron-scattering; the committed V3 file and upstream's Al2O3 config have no charge section. Left untouched.
- Not done: sapphire config.txt charge section (needs the epsilon and tensor-axis decisions, see DECISIONS Open); native macOS build (Geant4 11 install appears to exist at ~/Geant_11_for_tutorials_install, unverified).
- Next: piece 2, polaron plumbing from es-polaron-plumbing (ee572328).

## 2026-12-01 (late) - hole-mass axis, epsilon (Israel + Claude)
- Settled: light hole mass along c; config line must be `hmass_tensor 6.3 6.3 0.36` (V3 working-tree line has it backwards). Recorded as a bug in DECISIONS.
- Decided: D = 0 in code; scalar epsilon 10.26; epsilon_perp/epsilon_par for the Onsager code.
- Verified: GetPermittivity() read only in G4CMPInterValleyRate.cc; sqrt(9.2725*11.3486) = 10.258; Onsager radius 81.4 / 90.1 um at 20 mK.
- New open items: invalid `rhombohedral 4.778 Ang 120 deg` lattice line; Krupka citation (MTT 47, 752 vs MST 10, 387).
- No code changes.

## 2026-12-01 (late) - sapphire charge section (with Claude)
- CrystalMaps/Al2O3/config.txt: added pairEnergy 27.0 eV, fanoFactor 0.382 (confirmed by Israel), hmass_tensor 6.3 6.3 0.36, epsilon 10.26, with comments on the frame (z = c) and what is still missing.
- Fixed: SetHoleMass/SetHoleMassTensor used exception code Lattice010, already upstream's "no L0" code; now Lattice020.
- Checks: Al2O3 loads with no exceptions; m_cond = 0.9692 m_e; Dump() vs pristine upstream differs only in pairEnergy, fanoFactor, hmass(_tensor), epsilon (phonon parameters identical). testHoleMassTensor 0 failures; phonon and charge example outputs still bit-identical to upstream.

