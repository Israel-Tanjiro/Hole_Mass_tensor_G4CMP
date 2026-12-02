# NEXT (overnight tasks)

Only the tasks below may be done in an overnight run. Branch: `night/YYYY-MM-DD` off `polaron-v10-07`.
Never push, never delete, never touch other branches. End with a LOG.md entry.
If a physics choice comes up that this file and DECISIONS.md do not settle: record the question in LOG.md and stop that task.

## 2026-12-02

### Task 2 - electron polaron mass as a lattice constant
- Lattice keyword `polaronMass_e <m/m_e>`; Al2O3: 0.300 (Heinz et al.). No run-time command (material constant).
- G4CMPBareToPolaron uses it for E' = p^2/2m_p and sets the polaron's dynamic mass; particle-definition mass only as fallback.
- 0.29-0.32 is a systematic: edit the config value. Document it; no sweep machinery.
- Tests updated; Ge/Si bit-identical.

### Task 1 - LO emission process (piece 5a)
- G4CMPLOPhononEmission on bare electrons, rate G4CMPLOPhononRate (unit weights = bound), only in lattices with LO modes, RNG-free when inactive.
- Mode chosen by rate share; q log-uniform in [p - p', p + p'] (dGamma/dq ~ 1/q), azimuth uniform; accept with cos^2(theta_q) (par) or sin^2(theta_q) (perp), theta_q vs lattice z (c); rejection = no emission.
- Electron: p' = p - q, E' = E - hbar w_s (exact).
- hbar w_s -> acoustic phonons at the emission point (G4CMPEnergyPartition, Debye split, downsampled); switch /g4cmp/loEnergyToPhonons ($G4CMP_LO_TO_PHONONS), default true; else local deposit.
- Tests: energy and momentum conservation per emission; cascade 9 eV -> < 48 meV ends in BareToPolaron; independent Python Monte Carlo of the same model (mode fractions, emissions per electron, time to 48 meV) agrees within statistics; Ge/Si examples bit-identical.

### Unblocked (2026-12-02 decisions), not yet scheduled
- Piece 5b: DONE 2026-12-02 (LA only; TA open in DECISIONS.md). Impurity scattering for the sub-sonic stage is a later piece.
- Trapped-charge registry: DONE 2026-12-02. Coulomb field on e-polarons: DONE 2026-12-02 (convergence test at R_cut = 1, 3, 10 r_c and ~5 um still to run). Recombination: DONE 2026-12-02. Next: Shockley-Ramo readout; the R_cut convergence test (1, 3, 10 r_c, ~5 um) can run now.
- Cloud: Geant4 10.7.4 built (/home/claude/g4-107/install, build-107); run every test on both 10.7.4 and 11.3.2.
