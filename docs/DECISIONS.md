# Decisions
One line per decision: date - decision - reason. Newest at the bottom.

- 2026-11-30 - Goal of the polaron work is to reproduce the measured charge jumps on sapphire qubits - the observable that validates the transport.
- 2026-12-01 - Holes self-trap and stop where they form; no hole drift, hopping postponed - small-polaron self-trapping (E_ST ~ 0.77 eV); hopping is thermally activated and negligible at mK.
- 2026-12-01 - Add electron-hole Coulomb attraction (Onsager) - at 20 mK the Onsager radius is ~80 um; without it jump sizes are overestimated.
- 2026-12-01 - Rebuild on the latest G4CMP (V10-07-01 / develop), porting in pieces, not merging the old branch - upstream merge needs a current base; fixes the Geant4 10.7 vs 11 mismatch.
- 2026-12-01 - Keep BareToPolaron, drop PolaronFormation (V1) - two processes doing the same job; kill-and-replace keeps momentum.
- 2026-12-01 - Sapphire config gets sapphire-only values (epsilon 9.4/11.6, no intervalley) - current file has Ge values.
- 2026-12-01 - All project knowledge lives in docs/ of this repo - no information depends on a chat session.

- 2026-12-01 - New branch `polaron-v10-07` starts from upstream tag `g4cmp-V10-07-01`; first commit is docs/ only, build/ in .gitignore - clean base for upstream PRs; build output never tracked.
- 2026-12-01 - Hole mass tensor re-implemented, not ported from V1 - V1 hole maps lack the c_light factor of the electron maps (v off by c_light in G4 units; latent, V1 callers only use the direction), mix kinetic and crystal momentum conventions, and G4LatticePhysical rotated holes twice via a mutable member of the shared logical lattice (wrong for any non-trivial orientation, data race in MT).
- 2026-12-01 - Hole maps follow the upstream electron convention exactly (p = kinetic momentum, v = p/m_h, P_Q = M.p/m_h, E = v.M.v/2), no valleys, principal axes = lattice axes - one convention for both carriers; for uniaxial sapphire the principal axes are the crystal axes, so no extra rotation is needed.
- 2026-12-01 - Keyword `hmass_tensor mxx myy mzz`; scalar `hmass` gives an isotropic tensor; GetHoleMass() = conductivity mass, exactly hmass when isotropic - Ge/Si configs and results unchanged (verified bit-identical).
- 2026-12-01 - Hole MapPtoEkin uses b/(sqrt(b+mc2^2)+mc2) - the upstream form sqrt(b+mc2^2)-mc2 loses ~1e-5 relative at 1 ueV (kT at 20 mK); electron code left as upstream (separate upstream issue).
- 2026-12-01 - Piece 1 is lattice + reader + tests only; no process uses the hole maps yet - holes self-trap (decision above); wiring is needed only if hot-hole transport before self-trapping matters.
- 2026-12-01 - Reference build: Geant4 11.3.2 built from source in the cloud workspace, data limited to ENSDFSTATE3.0 (from conda-forge) - CERN data servers unreachable there; enough for phonon and charge examples, not for g4cmpIonize (FTFP_BERT needs G4EMLOW etc.).
- 2026-12-01 - Hole masses: light mass along c. From the k.p dispersion E(k) = A k_z^2 + B k_perp^2 with z = c (D3d principal axis): m_par = hbar^2/2A ~ 0.36 m0 (along c), m_perp ~ 6.3 m0 (basal plane). G4CMP's crystal frame has z || c (trigonal Cij: C33 axial, C14 = -22.7 GPa) and hmass_tensor is diag(mXX, mYY, mZZ) in that frame with no rotation, so the config line is `hmass_tensor 6.3 6.3 0.36  # m_perp m_perp m_par(c)`.
- 2026-12-01 - BUG (V3 working-tree config, uncommitted): `hmass_tensor 0.36 6.3 6.3` puts the light mass along x (an a-axis). It copies the Ge electron-valley convention diag(m_l, m_t, m_t), which only works with a valley rotation; holes have none. Fixed on polaron-v10-07 when the sapphire charge section is written.
- 2026-12-01 - D = 0 in the code: G4CMP supports only a diagonal mass tensor, so trigonal warping of the hole band is neglected. The Ch. 4 vs App. A inconsistency in D stays a thesis question (Open).
- 2026-12-01 - Scalar `epsilon 10.26` for sapphire = sqrt(eps_perp eps_par) with eps_perp = 9.2725, eps_par = 11.3486 at ~4 K. Point charge in a uniaxial crystal: phi(r) = q / [4 pi eps0 eps_perp sqrt(eps_par) sqrt((x^2+y^2)/eps_perp + z^2/eps_par)]; effective eps is sqrt(eps_perp eps_par) in the basal plane, eps_perp along c. Scalar is currently read only by G4CMPInterValleyRate (unused for sapphire), so it has no effect today. Onsager radius at 20 mK: 81.4 um (in-plane), 90.1 um (along c).
- 2026-12-01 - New pair-attraction (Onsager) code uses new config keys `epsilon_perp 9.27` and `epsilon_par 11.35` with the exact anisotropic potential above (analytic, no cost). Shockley-Ramo weighting potentials need the anisotropic eps too, but in the field solver (COMSOL/FEniCS), not in G4CMP.
- 2026-12-01 - Sapphire pairEnergy 27.0 eV and fanoFactor 0.382 confirmed correct (Israel).
- 2026-12-01 - Sapphire charge section on polaron-v10-07 has only settled values (pairEnergy, fanoFactor, hmass_tensor 6.3 6.3 0.36, epsilon 10.26); bandgap and emass left out for now - either one flags a charge lattice (G4CMP-633 check), which then requires l0_e/l0_h or acDeform_e/h (fatal otherwise), and those are not set for sapphire yet.
- 2026-12-01 - Froehlich coupling: the code uses the per-mode alpha_s directly (Gamma = pi sum_s alpha_s omega_s F(E/hbar omega_s)); their sum (1.36) is never needed. Quote 1.2-1.4 as a single effective alpha. The Ch. 4 "alpha = 3-5" sentence is wrong (no reasonable inputs give it; likely left from the alpha<->lambda mapping error) and is to be deleted from the thesis. Check: single-mode alpha = (1/eps_inf - 1/eps_s) sqrt(m*/m_e) sqrt(Ry/hbar omega) with eps_inf 3.1, eps_s 10.3: 1.66 (m* 0.4, 100 meV), 1.44 (m* 0.3, 100 meV), 2.15 (m* 0.4, 60 meV).
- 2026-12-01 - Piece 2 ports only the polaron plumbing from es-polaron-plumbing (ee572328): no lattice files (V10-07-01 + piece 1 win), no whitespace churn, no Luke/example/python changes. Hole polarons get the stacking-action mass hook but no transport (holes self-trap). minKEPolaron/minKHPolaron must be defined in G4CMPSurfaceProperty, else the boundary process reads -1.
- 2026-12-01 - One session writes to the repository at a time; the thesis session is read-only for code.


## Open
- D term of the hole k.p Hamiltonian: Ch. 4 vs App. A inconsistency (thesis question; code uses D = 0, see above).
- Electron mass: config has 0.4/0.38/0.38 (anisotropic); check the source (Gamma minimum, near-isotropic).
- Report upstream: electron MapPtoEkin cancellation at ueV energies; testHVtransform returns 53 "diffs" on the pristine tag.
- Lattice line `rhombohedral 4.778 Ang 120 deg` (Al2O3 config, also upstream) is not a valid cell: three 120 deg angles give a+b+c = 0, coplanar basis, zero volume. Sapphire: hexagonal a = 4.759 Ang, c = 12.99 Ang, or rhombohedral a = 5.128 Ang, alpha = 55.28 deg. No effect on mass tensor or Cij; affects orienting the crystal by Miller indices in the geometry. Check how G4CMPCrystalGroup/G4LatticePhysical use the basis, then fix (also upstream).
- Citation for eps_perp = 9.2725, eps_par = 11.3486 (~4 K): Krupka et al. 1999, either IEEE Trans. MTT 47, 752 (sapphire tensor 4.2-300 K, likely source) or Meas. Sci. Technol. 10, 387. Values seen quoted in arXiv:quant-ph/0607156; confirm from the original table.
- Before the six-mode rate goes in: confirm the alpha_s values come from Heinz et al., PRL 90, 247401 (PDF in the Polarons folder) or were computed from its LO/TO frequencies; use the same electron mass m* that was used to compute them (alpha ~ sqrt(m*)).
- Sapphire bandgap: start from French, J. Am. Ceram. Soc. 1990 (french1990.pdf), ~8.8 eV at room T, plus the low-T correction. V3's 8.6 eV is unreferenced.
- Sapphire electron mass: start from "Quantum transport of electronic polarons in sapphire.pdf". V3's 0.4/0.38/0.38 is unreferenced.
- Acoustic deformation potentials: V3's 11 / 3.4 eV are cited to Cabrera et al. 2010, a Ge/Si paper; unreferenced for sapphire. Needed (with bandgap and emass) before the lattice can carry charges.
