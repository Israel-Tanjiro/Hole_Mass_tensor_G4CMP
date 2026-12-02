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

## Open
- Froehlich alpha: per-mode values sum to ~1.36; defense used ~1.2; a Ch. 4 paragraph says 3-5. Choose one and cite it.
- D term of the hole k.p Hamiltonian: Ch. 4 vs App. A inconsistency.
- Electron mass: config has 0.4/0.38/0.38 (anisotropic); check the source (Gamma minimum, near-isotropic).
- pairEnergy 27 eV and Fano 0.382 for sapphire: confirm references.
- Sapphire hole tensor axis order: G4CMP lattice frame has the c-axis along z (trigonal Cij: C33 axial, C14 != 0), so V3's `hmass_tensor 0.36 6.3 6.3` puts the distinct mass on x. Should be `6.3 6.3 0.36` (light along c) or `0.36 0.36 6.3` (heavy along c): check the k.p source.
- G4CMP takes one scalar `epsilon`; sapphire is 9.4 (perp) / 11.6 (par c) at room T and somewhat lower at 4 K (values to confirm). Choose which scalar (and where the anisotropy matters: Onsager radius, impurity scattering).
- Report upstream: electron MapPtoEkin cancellation at ueV energies; testHVtransform returns 53 "diffs" on the pristine tag.
