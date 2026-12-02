# Decisions
One line per decision: date - decision - reason. Newest at the bottom.

- 2026-11-30 - Goal of the polaron work is to reproduce the measured charge jumps on sapphire qubits - the observable that validates the transport.
- 2026-12-01 - Holes self-trap and stop where they form; no hole drift, hopping postponed - small-polaron self-trapping (E_ST ~ 0.77 eV); hopping is thermally activated and negligible at mK.
- 2026-12-01 - Add electron-hole Coulomb attraction (Onsager) - at 20 mK the Onsager radius is ~80 um; without it jump sizes are overestimated.
- 2026-12-01 - Rebuild on the latest G4CMP (V10-07-01 / develop), porting in pieces, not merging the old branch - upstream merge needs a current base; fixes the Geant4 10.7 vs 11 mismatch.
- 2026-12-01 - Keep BareToPolaron, drop PolaronFormation (V1) - two processes doing the same job; kill-and-replace keeps momentum.
- 2026-12-01 - Sapphire config gets sapphire-only values (epsilon 9.4/11.6, no intervalley) - current file has Ge values.
- 2026-12-01 - All project knowledge lives in docs/ of this repo - no information depends on a chat session.

## Open
- Froehlich alpha: per-mode values sum to ~1.36; defense used ~1.2; a Ch. 4 paragraph says 3-5. Choose one and cite it.
- D term of the hole k.p Hamiltonian: Ch. 4 vs App. A inconsistency.
- Electron mass: config has 0.4/0.38/0.38 (anisotropic); check the source (Gamma minimum, near-isotropic).
- pairEnergy 27 eV and Fano 0.382 for sapphire: confirm references.
