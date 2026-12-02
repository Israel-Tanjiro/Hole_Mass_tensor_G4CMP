# Polaron transport in G4CMP: project plan

Read this file, `DECISIONS.md` and the end of `LOG.md` at the start of every session.
Whiteboard of this plan: https://claude.ai/artifact/UsXaCjQ4qCoRA16BCQku8k

## Goal
Reproduce the measured **charge jumps** (offset-charge jumps) of sapphire qubits with G4CMP:
particle hit -> charge carriers -> polarons -> trapping -> induced charge on the qubit islands.

## Where things stand (audit, 2026-12-01)
| Folder | What it is |
|---|---|
| `Hole_Mass_tensor_G4CMP` (this repo) | Real repo. Branches V1 `hole-mass-tensor-impl` -> V2 `v2-polaron-particle-types` -> V3 `v3-full-polaron-scattering`, on G4CMP V10-01-01 (+6,100 lines). |
| `G4CMP_Mass_Hole_Tensor` | Older copy of this repo at V1. Nothing new. |
| `G4CMP_Electron_Sapphire` | Upstream master + uncommitted polaron "plumbing" that V3 lacks (IsPolaron helpers, boundary, stacking, track info, surface property, Luke, VDriftProcess, EnergyPartition) + 4 Python scripts. Its lattice code is older than V3. Saved on branch `es-polaron-plumbing`. |
| `Hole_Mass_Tensor_polaron` | Install prefix (headers, lib, share), linked to Geant4 10.7.4. No sources. |

Main finding: **the V3 physics never runs.** `G4CMPPhysics.cc` registers V1 `G4CMPPolaronFormation` + Luke + Ge intervalley.
`G4CMPBareToPolaron` and `G4CMPPolaronScattering` are never registered; polaron particles have no processes.
Hard-coded values: v = 1.1e4 m/s, E_loss = 59.7 meV, six-mode table, masses 0.3 / 3.6 m_e.
`CrystalMaps/Al2O3/config.txt` has Ge values (epsilon 16.2, ivDeform/ivEnergy, EDELWEISS ivQuad*, alpha 0.3/eV). `build/` is tracked in git (266 files).

## Steps
**Step 0 - back up (no physics changes)**
- [x] `docs/` created; old notes archived in `docs/history/`
- [x] `G4CMP_Electron_Sapphire` uncommitted work committed on branch `es-polaron-plumbing`
- [x] Remove `build/` from git (on the new branch) - branch `polaron-v10-07` never tracked it; build/ in .gitignore
- [x] Sapphire `config.txt` charge section (on polaron-v10-07): `pairEnergy 27.0 eV`, `fanoFactor 0.382`, `hmass_tensor 6.3 6.3 0.36` (light along c), `epsilon 10.26`, no intervalley values
- [x] Add bandgap 9.1 eV, emass 0.25, acDeform_e 19 eV, acDeform_h 19 eV (placeholder) - Al2O3 is now a charge lattice (2026-12-01)
- [ ] Lattice line: replace invalid `rhombohedral 4.778 Ang 120 deg` with a valid sapphire cell (see DECISIONS Open)

**Step 1 - one clean branch on the latest G4CMP (V10-07-01 or develop)**, ported in pieces, each built and tested:
Branch: `polaron-v10-07` (from tag `g4cmp-V10-07-01`), reference build Geant4 11.3.2.
1. [x] Hole mass tensor (lattice + reader) - own small upstream PR (aac1d46b, 2026-12-01)
2. [x] Polaron plumbing from `es-polaron-plumbing` (2026-12-01; see DECISIONS for what was and was not ported)
3. [x] Six-mode Froehlich LO rate, parameters in `config.txt` (G4CMPLOPhononRate, `loMode` lines; 2026-12-01)
4. [x] `BareToPolaron`: electron -> large polaron; **hole self-traps at creation** (immediate conversion, created at rest, kinetic + self-trapping energy deposited as phonons locally); test asserts zero hole drift steps
5. [x] 5a LO emission process (G4CMPLOPhononEmission) and [x] e-polaron mass in config (polaronMass_e), night/2026-12-02.
   [ ] 5b polaron scattering (acoustic) and G4CMPTimeStepper fix for polarons (charge sign, mass, L0): needs the polaron acoustic-scattering decision

Drop or postpone: `PolaronFormation` (V1), `ScatteringRateInterface`, `PolaronOpticalScattering`, hopping (negligible at mK), separate polaron boundary process.

New physics:
- electron-hole Coulomb attraction / geminate recombination: exact uniaxial potential with new keys `epsilon_perp 9.27`, `epsilon_par 11.35` (Onsager radius 81 um in-plane, 90 um along c, at 20 mK)
- trapping via existing `G4CMPDriftTrappingProcess`, N_t and sigma_t from config
- Shockley-Ramo readout: final positions -> Delta n_g = [phi_w(r_e) - phi_w(r_h)]/2 per qubit (geometry from the DXF -> G4CMP pipeline); weighting potentials from the field solver with anisotropic eps

**Step 2 - validate**
- each process alone vs a Python reference (single process, monoenergetic source)
- fit N_t, sigma_t to the measured jump-size distribution
- predict the jump rate and the qubit-qubit correlations

## The chain
Energy deposit (N_eh = E/eps_eh) -> LO emission (6 modes, down to 48 meV) -> polaron forms (e drifts, h self-traps)
-> electron transport (acoustic + impurity) -> e-h attraction (Onsager) -> trapping (N_t, sigma_t)
-> Shockley-Ramo (Delta n_g per qubit) -> compare with the charge-jump data.

Note: no applied field on a qubit chip, so bias-driven arguments (e.g. "above 48 mV the carrier emits") do not apply.

## Working rhythm (4 h/day)
30 min: read the overnight report, merge or reject. 3 h: physics and code. 30 min: write `NEXT.md`, update `DECISIONS.md`.
Overnight runs: only on `night/YYYY-MM-DD` branches, only tasks in `NEXT.md`, never push or delete, end with a `LOG.md` entry.

## Data still needed
Charge-jump measurement (n_g traces or jump sizes, number of qubits, duration, correlations); chip DXF and substrate thickness; background rate or source.
